/// ================================================================
/// 定数バッファ
/// ================================================================
#include "OceanRender.hlsli"
#include "OceanNoise.hlsli"

/// ================================================================
/// テクスチャ
/// ================================================================
Texture2D<float4> FoamTexture : register(t3); // 泡ノイズテクスチャ
TextureCube<float4> EnvironmentMap : register(t4); // SkyBox cubemap
Texture2D<float4> SceneColor : register(t5);
Texture2D<float> SceneDepth : register(t6);
SamplerState LinearWrap : register(s0);

/// ================================================================
/// 入力（VS からの出力）
/// ================================================================
struct PSInput
{
    float4 SvPos : SV_POSITION;
    float3 WorldPos : TEXCOORD0;
    float3 Normal : TEXCOORD1;
    float2 UV : TEXCOORD2;
    float Foam : TEXCOORD3;
    float3 ViewDir : TEXCOORD4;
    float4 DetailVariation : TEXCOORD5;
};

/// ================================================================
/// ユーティリティ
/// ================================================================

/// ================================================================
/// 視線角と垂直入射の反射率から Fresnel 反射率を近似する
/// ================================================================
float FresnelSchlick(float cosTheta, float F0)
{
    return F0 + (1.0 - F0) * pow(saturate(1.0 - cosTheta), 5.0);
}

/// ================================================================
/// 粗さと半角ベクトルから GGX の法線分布を求める
/// ================================================================
float GGX_NDF(float NdotH, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float d = (NdotH * NdotH) * (a2 - 1.0) + 1.0;
    return a2 / (3.14159265 * d * d + 1e-7);
}

/// ================================================================
/// 視線または光源方向の遮蔽を Schlick–GGX で近似する
/// ================================================================
float SchlickGGX(float NdotV, float roughness)
{
    float k = (roughness + 1.0) * (roughness + 1.0) / 8.0;
    return NdotV / (NdotV * (1.0 - k) + k + 1e-7);
}

/// ================================================================
/// 反射方向の高さに応じて空の色を補間する
/// ================================================================
float3 GetSkyColor(float3 reflectDir)
{
    float t = saturate(reflectDir.y * 0.5 + 0.5);
    return lerp(SkyColorHorizon, SkyColorZenith, t * t);
}

/// ================================================================
/// ワールド座標から細波の勾配を求め、画素で解像できない成分を弱める
/// ================================================================
float2 WaveDetailSlope(float2 position, float time)
{
    float2 warp = float2(
        sin(dot(position, float2(0.24, 0.15)) - time * 0.61),
        sin(dot(position, float2(-0.12, 0.31)) + time * 0.45));
    float2 p = position + warp * 0.85;
    float3 phase = float3(
        dot(p, float2(0.86, 0.41)) - time * 1.7,
        dot(p, float2(-0.58, 1.37)) - time * 2.1,
        dot(p, float2(1.92, -0.49)) - time * 2.55);

    // 画面上で解像できない細波は徐々に弱める。
    float3 wave = cos(phase) * (1.0 - smoothstep(0.55, 2.2, fwidth(phase)));
    return wave.x * float2(0.70, 0.33)
         + wave.y * float2(-0.26, 0.56)
         + wave.z * float2(0.30, -0.08);
}

/// ================================================================
/// シーン深度から水面下の色と水による被覆率を求める
/// ================================================================
float3 ShadeTransmission(PSInput input, float3 normal, out float waterCoverage)
{
    waterCoverage = 1.0;

    // 画面上の位置と深度から、屈折先のシーンを調べる。
    uint width, height;
    SceneDepth.GetDimensions(width, height);
    float2 dimensions = float2(width, height);
    float2 uv = input.SvPos.xy / dimensions;
    float surfaceDepth = input.SvPos.z;
    float depth = SceneDepth.Load(int3(int2(input.SvPos.xy), 0));
    if (depth >= 1.0 || depth <= surfaceDepth)
    {
        return OceanDeepColor;
    }

    float3 bottom = ReconstructWorldPosition(uv, depth);

    // 水上の物体が水中に二重に映るのを防ぐため、屈折対象から外す。
    if (bottom.y > input.WorldPos.y)
    {
        return OceanDeepColor;
    }

    // 屈折には水面直下の画素を使い、水の厚さに応じた吸収と集光模様を適用する。
    float thickness = length(bottom - input.WorldPos);
    float verticalDepth = max(input.WorldPos.y - bottom.y, 0.0);
    waterCoverage = smoothstep(0.0, 0.35, thickness);
    float transmittance = exp(-max(WaterAbsorption, 0.0) * thickness);
    float3 bottomColor = SceneColor.SampleLevel(LinearWrap, uv, 0).rgb;
    float caustics = CausticsPattern(bottom.xz) * CausticsStrength;
    caustics *= smoothstep(0.0, 0.3, verticalDepth) * exp(-0.35 * verticalDepth);
    bottomColor += bottomColor * float3(0.48, 0.83, 1.0) * caustics;
    float3 waterTint = lerp(float3(1.0, 1.0, 1.0), saturate(0.62 + OceanShallowColor * 0.55), waterCoverage);
    return lerp(OceanDeepColor, bottomColor * waterTint, transmittance);
}

/// ================================================================
/// スクリーン空間で反射レイとシーン深度の交差を探す
/// ================================================================
bool TraceScreenReflection(PSInput input, float3 normal, out float3 reflectedColor)
{
    reflectedColor = 0.0;
    uint width, height;
    SceneDepth.GetDimensions(width, height);
    float2 dimensions = float2(width, height);
    float3 rayDirection = normalize(reflect(-normalize(input.ViewDir), normal));
    float3 rayOrigin = input.WorldPos + normal * 0.05;

    // 反射レイを進め、シーン深度と交差した画素の色を鏡像として採用する。
    const int stepCount = 64;
    const float stepLength = 0.4;
    for (int step = 1; step <= stepCount; ++step)
    {
        float distanceAlongRay = step * stepLength;
        float3 rayPosition = rayOrigin + rayDirection * distanceAlongRay;
        float4 clipPosition = mul(float4(rayPosition, 1.0), ViewProjection);
        if (clipPosition.w <= 0.0)
        {
            break;
        }

        float3 ndc = clipPosition.xyz / clipPosition.w;
        float2 uv = ndc.xy * float2(0.5, -0.5) + 0.5;
        if (ndc.z < 0.0 || ndc.z > 1.0 || any(uv <= 0.0) || any(uv >= 1.0))
        {
            break;
        }

        int2 pixel = int2(uv * dimensions);
        float sceneDepth = SceneDepth.Load(int3(pixel, 0));
        if (sceneDepth >= 1.0 || sceneDepth > ndc.z)
        {
            continue;
        }

        float2 pixelUV = (float2(pixel) + 0.5) / dimensions;
        float3 scenePosition = ReconstructWorldPosition(pixelUV, sceneDepth);
        if (distance(scenePosition, rayPosition) <= max(0.25, stepLength * 1.5))
        {
            reflectedColor = SceneColor.SampleLevel(LinearWrap, pixelUV, 0).rgb;
            return true;
        }
    }
    return false;
}

/// ================================================================
/// 水中から見た海面の透過色と反射色を合成する
/// ================================================================
float3 ShadeWaterUnderside(PSInput input, float3 normal, float3 viewDirection)
{
    // 入射角から全反射になるかを判定する。
    const float waterIOR = 1.333;
    float cosIncident = saturate(dot(normal, viewDirection));
    float sinTransmittedSquared = waterIOR * waterIOR * (1.0 - cosIncident * cosIncident);
    if (sinTransmittedSquared >= 1.0)
        return UnderwaterColor; // 全反射

    // 透過方向と水面の反射率を求め、空の色を取得する。
    float cosTransmitted = sqrt(1.0 - sinTransmittedSquared);
    float s = (waterIOR * cosIncident - cosTransmitted) / (waterIOR * cosIncident + cosTransmitted);
    float p = (cosIncident - waterIOR * cosTransmitted) / (cosIncident + waterIOR * cosTransmitted);
    float fresnel = 0.5 * (s * s + p * p);
    float3 direction = refract(-viewDirection, normal, waterIOR);
    float3 sky = UseEnvironmentMap > 0.5
        ? EnvironmentMap.SampleLevel(LinearWrap, direction, 0).rgb : GetSkyColor(direction);

    // 透過方向に対応する画素から、水面より上のシーン色を探す。
    uint width, height;
    SceneDepth.GetDimensions(width, height);
    float2 dimensions = float2(width, height);
    float2 uv = input.SvPos.xy / dimensions;
    float2 deviation = mul(direction + viewDirection, (float3x3) WaterView).xy;
    float2 shiftedUV = uv + deviation * float2(dimensions.y / dimensions.x, -1.0) * ScreenRefraction;
    if (all(shiftedUV > 0.0) && all(shiftedUV < 1.0))
    {
        float depth = SceneDepth.Load(int3(int2(shiftedUV * dimensions), 0));
        if (depth < 1.0 && depth > input.SvPos.z)
        {
            float3 receiver = ReconstructWorldPosition(shiftedUV, depth);
            if (receiver.y > input.WorldPos.y)
                sky = SceneColor.SampleLevel(LinearWrap, shiftedUV, 0).rgb;
        }
    }
    return lerp(sky, UnderwaterColor, fresnel);
}

/// ================================================================
/// FFT 海面の反射・透過・太陽光・泡を合成して描画する
/// ================================================================
float4 main(PSInput input, bool frontFace : SV_IsFrontFace) : SV_TARGET
{
    // 浅瀬の設定に応じて、海面法線に細波を重ねる。
    bool shallowWater = UseShallowWater > 0.5 || GerstnerActive > 0.5;
    float3 N = normalize(input.Normal);
    if (shallowWater)
    {
        // 反射に見える細波にも場所ごとのずれと強弱を与える。
        float2 detailXZ = input.WorldPos.xz + input.DetailVariation.xy;
        float2 wave = WaveDetailSlope(detailXZ, FoamTime);
        if (input.DetailVariation.w > 0.0)
            wave = lerp(wave, WaterDetailNoiseSlope(detailXZ, FoamTime), input.DetailVariation.w);
        N = normalize(N - float3(wave.x, 0.0, wave.y) * (DetailNormalStrength * (1.0 + input.DetailVariation.z)));
    }

    // 視線を求め、水面の裏側では水中用の色を返す。
    float3 V = normalize(input.ViewDir);
    if (GerstnerActive > 0.5 && !frontFace)
        return float4(ShadeWaterUnderside(input, -N, V), 1.0);

    // 反射とライティングに使う角度を計算する。
    float3 L = normalize(SunDirection);
    float3 halfVector = V + L;
    float3 H = halfVector * rsqrt(max(dot(halfVector, halfVector), 1e-6));

    float NdotV = saturate(dot(N, V));
    float NdotL = saturate(dot(N, L));
    float NdotH = saturate(dot(N, H));
    float VdotH = saturate(dot(V, H));

    // 水の垂直入射時の反射率（約 0.02）から Fresnel 反射を求める。
    float F0 = max(FresnelBias, 0.02);
    float fresnel = FresnelSchlick(NdotV, F0);

    // 環境マップ（スカイボックス相当をシンプルに近似）
    float3 reflectDir = reflect(-V, N);
    float3 reflectionColor = (UseEnvironmentMap > 0.5)
        ? EnvironmentMap.Sample(LinearWrap, reflectDir).rgb
        : GetSkyColor(reflectDir);
    if (shallowWater && ScreenRefraction > 0.0)
    {
        float3 screenReflection;
        if (TraceScreenReflection(input, N, screenReflection))
        {
            reflectionColor = lerp(reflectionColor, screenReflection, saturate(ScreenRefraction * 10.0));
        }
    }

    // 水面の高さで浅瀬色と深海色を混ぜ、環境マップを屈折方向から参照する。
    float surfaceHeightTint = saturate(input.WorldPos.y * 0.3 + 0.5);
    float3 waterColor = lerp(OceanDeepColor, OceanShallowColor, surfaceHeightTint);
    float3 refractionColor = waterColor;
    float waterCoverage = 1.0;
    if (shallowWater)
    {
        refractionColor = ShadeTransmission(input, N, waterCoverage);
        fresnel *= waterCoverage;
    }
    else if (UseEnvironmentMap > 0.5 && RefractionStrength > 0.0)
    {
        float3 refractDir = refract(-V, N, 1.0 / 1.333);
        float3 environmentRefraction = EnvironmentMap.Sample(LinearWrap, refractDir).rgb;
        refractionColor = lerp(waterColor, environmentRefraction, saturate(RefractionStrength));
    }

    // 反射と屈折を Fresnel で合成
    float3 baseColor = lerp(refractionColor, reflectionColor, fresnel);

    // 太陽光の鏡面反射を Cook–Torrance モデルで計算する。
    float roughness = max(OceanRoughness, 0.045);
    float D = GGX_NDF(NdotH, roughness);
    float G = SchlickGGX(NdotV, roughness) * SchlickGGX(NdotL, roughness);
    float F = FresnelSchlick(VdotH, F0);

    // Cook-Torrance BRDF
    float denom = 4.0 * NdotV * NdotL + 1e-7;
    float3 specular = (D * G * F / denom) * SunColor * SunPower * NdotL;
    if (shallowWater)
    {
        float peak = max(specular.r, max(specular.g, specular.b));
        specular /= 1.0 + peak;
    }

    // 逆光を受ける高い波頭に青緑色の透過光を加える。
    float sssView = saturate(dot(-V, L)); // 逆光方向への傾き
    float sssHeight = saturate(input.WorldPos.y * 0.3 + 0.5); // 高さで強くなる
    float sssFactor = pow(sssView, 3.0) * sssHeight * SSSStrength;
    float3 sssColor = OceanShallowColor * sssFactor * SunColor;

    // 波頭の泡の強度にスクロールする泡模様を掛ける。
    float2 foamUV1 = input.UV * 4.0 + FoamTime * FoamScrollSpeed * float2(0.025, 0.018);
    float2 foamUV2 = input.UV * 2.5 + float2(0.1, 0.05)
                   + FoamTime * FoamScrollSpeed * float2(-0.016, 0.03);

    float foamNoise = FoamTexture.Sample(LinearWrap, foamUV1).r
                    * FoamTexture.Sample(LinearWrap, foamUV2).g;

    // Jacobian 泡強度にノイズを掛けてマスク
    float foamMask = saturate(input.Foam / max(FoamSoftness, 0.01));
    float foamIntensity = foamMask * foamNoise;

    // 反射・屈折・太陽光・泡を合成する。
    float3 finalColor = baseColor + (specular + sssColor) * waterCoverage;

    // 泡を上乗せ（白い泡色で上書き）
    finalColor = lerp(finalColor, FoamColor, foamIntensity);

    // 最低限のアンビエント（真っ暗になるのを防ぐ）
    finalColor += OceanDeepColor * 0.03;

    // 浅瀬の出力は背景色との合成済みなので、ブレンドで背景を二重に重ねない。
    float alpha = shallowWater ? 1.0 : saturate(OceanOpacity + fresnel * (1.0 - OceanOpacity));
    alpha = max(alpha, foamIntensity);

    return float4(finalColor, alpha);
}
