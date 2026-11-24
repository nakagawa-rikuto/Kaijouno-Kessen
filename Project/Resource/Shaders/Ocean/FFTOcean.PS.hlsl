
/// ================================================================
/// 定数バッファ
/// ================================================================
cbuffer OceanRenderCB : register(b1)
{
    float3 SunDirection;        // 太陽方向（正規化済み、光源→シーン方向の逆）
    float SunPower;             // 太陽強度
    float3 SunColor;            // 太陽色
    float FresnelBias;          // Fresnel 最小反射率

    float3 OceanDeepColor;      // 深海の色（暗い青）
    float OceanRoughness;       // 海面の粗さ（スペキュラの広がり）

    float3 OceanShallowColor;   // 浅瀬・波頂点の色（青緑）
    float SSSStrength;          // SSS 強度

    float3 FoamColor;           // 泡の色（白）
    float FoamSoftness;         // 泡のエッジ柔らかさ

    float3 SkyColorHorizon;     // 地平線の空の色
    float UseEnvironmentMap;    // 0: sky gradient, 1: environment cubemap

    float3 SkyColorZenith;      // 天頂の空の色
    float OceanOpacity;         // 海面の基本不透明度
    float FoamTime;             // 泡ノイズのアニメーション時間
    float FoamScrollSpeed;      // 泡ノイズのスクロール速度
    float2 RenderPadding;
    float RefractionStrength;   // Environment cubemap refraction amount
    float LongWaveAmplitude;
    float LongWaveCycles;
    float LongWaveSpeed;
    float UseShallowWater;
    float ScreenRefraction;
    float WaterAbsorption;
    float CausticsStrength;
    float CausticsScale;
    float CausticsSpeed;
    float DetailNormalStrength;
    float ShallowWaterPadding;
    matrix InverseViewProjection;
    matrix WaterView;
    matrix ViewProjection;
}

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
};

/// ================================================================
/// ユーティリティ
/// ================================================================

/// Schlick の Fresnel 近似
float FresnelSchlick(float cosTheta, float F0)
{
    return F0 + (1.0 - F0) * pow(saturate(1.0 - cosTheta), 5.0);
}

/// GGX/Trowbridge-Reitz 法線分布
float GGX_NDF(float NdotH, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float d = (NdotH * NdotH) * (a2 - 1.0) + 1.0;
    return a2 / (3.14159265 * d * d + 1e-7);
}

/// スペキュラ用幾何学減衰
float SchlickGGX(float NdotV, float roughness)
{
    float k = (roughness + 1.0) * (roughness + 1.0) / 8.0;
    return NdotV / (NdotV * (1.0 - k) + k + 1e-7);
}

/// 簡易スカイカラー
float3 GetSkyColor(float3 reflectDir)
{
    float t = saturate(reflectDir.y * 0.5 + 0.5);
    return lerp(SkyColorHorizon, SkyColorZenith, t * t);
}

float3 ReconstructWorldPosition(float2 uv, float depth)
{
    float2 ndc = uv * float2(2.0, -2.0) + float2(-1.0, 1.0);
    float4 world = mul(float4(ndc, depth, 1.0), InverseViewProjection);
    return world.xyz / world.w;
}

float CausticsPattern(float2 worldXZ)
{
    float2 p = worldXZ * CausticsScale;
    float t = FoamTime * CausticsSpeed;
    float2 warp = sin(p.yx * float2(1.37, 1.81) + float2(t, -t * 0.73))
                + 0.45 * sin(p * 0.53 - t * 0.61);
    float2 q = p + 0.72 * warp;
    float a = abs(sin(dot(q, float2(1.0, 0.57)) + t * 0.23));
    float b = abs(sin(dot(q, float2(-0.71, 1.18)) - t * 0.19));
    float edge = min(a, b);
    float breakup = 0.58 + 0.42 * sin(dot(p, float2(0.43, -0.69)) + t * 0.37);
    return (1.0 - smoothstep(0.02, 0.24, edge)) * breakup;
}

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

float3 ShadeTransmission(PSInput input, float3 normal, out float waterCoverage)
{
    waterCoverage = 1.0;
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
    // 水面より上にある物体は屈折先にしない。
    // ここを除外しないとPlayer本体が水中に透けたような白い二重像になる。
    if (bottom.y > input.WorldPos.y)
    {
        return OceanDeepColor;
    }

    // 法線で画面色をずらすと、水面上のPlayerが通常向きのまま二重に映る。
    // 屈折色は水面直下の画素だけを使い、反射は別のスクリーン空間レイで描画する。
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

bool TraceScreenReflection(PSInput input, float3 normal, out float3 reflectedColor)
{
    reflectedColor = 0.0;
    uint width, height;
    SceneDepth.GetDimensions(width, height);
    float2 dimensions = float2(width, height);
    float3 rayDirection = normalize(reflect(-normalize(input.ViewDir), normal));
    float3 rayOrigin = input.WorldPos + normal * 0.05;

    // 水面から反射方向へ進み、シーン深度と交差した画素の色を採用する。
    // これにより画面色を単にずらすだけの歪みではなく、足元側から反転する鏡像になる。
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
/// メイン
/// ================================================================
float4 main(PSInput input) : SV_TARGET
{
    float3 N = normalize(input.Normal);
    if (UseShallowWater > 0.5)
    {
        float2 wave = WaveDetailSlope(input.WorldPos.xz, FoamTime);
        N = normalize(N - float3(wave.x, 0.0, wave.y) * DetailNormalStrength);
    }
    float3 V = normalize(input.ViewDir);
    float3 L = normalize(SunDirection);
    float3 halfVector = V + L;
    float3 H = halfVector * rsqrt(max(dot(halfVector, halfVector), 1e-6));

    float NdotV = saturate(dot(N, V));
    float NdotL = saturate(dot(N, L));
    float NdotH = saturate(dot(N, H));
    float VdotH = saturate(dot(V, H));

    // --------------------------------------------------------
    //    Fresnel 反射
    //    水の屈折率 ~1.33 → F0 = ((1.33-1)/(1.33+1))^2 ≈ 0.02
    // --------------------------------------------------------
    float F0 = max(FresnelBias, 0.02);
    float fresnel = FresnelSchlick(NdotV, F0);

    // 環境マップ（スカイボックス相当をシンプルに近似）
    float3 reflectDir = reflect(-V, N);
    float3 reflectionColor = (UseEnvironmentMap > 0.5)
        ? EnvironmentMap.Sample(LinearWrap, reflectDir).rgb
        : GetSkyColor(reflectDir);
    if (UseShallowWater > 0.5 && ScreenRefraction > 0.0)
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
    if (UseShallowWater > 0.5)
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

    // --------------------------------------------------------
    //    スペキュラ
    //    サン・グリント：複雑な波面で太陽が無数にキラキラ反射する
    // --------------------------------------------------------
    float roughness = max(OceanRoughness, 0.045);
    float D = GGX_NDF(NdotH, roughness);
    float G = SchlickGGX(NdotV, roughness) * SchlickGGX(NdotL, roughness);
    float F = FresnelSchlick(VdotH, F0);

    // Cook-Torrance BRDF
    float denom = 4.0 * NdotV * NdotL + 1e-7;
    float3 specular = (D * G * F / denom) * SunColor * SunPower * NdotL;
    if (UseShallowWater > 0.5)
    {
        float peak = max(specular.r, max(specular.g, specular.b));
        specular /= 1.0 + peak;
    }

    // --------------------------------------------------------
    //    SSS
    //    波の頂点が逆光で透き通る青緑の輝き
    // --------------------------------------------------------
    // 視線が太陽の逆方向を見ていて、かつ波が高い部分に適用
    float sssView = saturate(dot(-V, L)); // 逆光方向への傾き
    float sssHeight = saturate(input.WorldPos.y * 0.3 + 0.5); // 高さで強くなる
    float sssFactor = pow(sssView, 3.0) * sssHeight * SSSStrength;
    float3 sssColor = OceanShallowColor * sssFactor * SunColor;

    // --------------------------------------------------------
    //    泡
    //    Jacobian ベースの泡強度に泡テクスチャを乗算してマスク
    // --------------------------------------------------------
    // 泡ノイズテクスチャをスクロールしてリアルに見せる
    float2 foamUV1 = input.UV * 4.0 + FoamTime * FoamScrollSpeed * float2(0.025, 0.018);
    float2 foamUV2 = input.UV * 2.5 + float2(0.1, 0.05)
                   + FoamTime * FoamScrollSpeed * float2(-0.016, 0.03);

    float foamNoise = FoamTexture.Sample(LinearWrap, foamUV1).r
                    * FoamTexture.Sample(LinearWrap, foamUV2).g;

    // Jacobian 泡強度にノイズを掛けてマスク
    float foamMask = saturate(input.Foam / max(FoamSoftness, 0.01));
    float foamIntensity = foamMask * foamNoise;

    // --------------------------------------------------------
    //    全要素を合成
    // --------------------------------------------------------
    float3 finalColor = baseColor + (specular + sssColor) * waterCoverage;

    // 泡を上乗せ（白い泡色で上書き）
    finalColor = lerp(finalColor, FoamColor, foamIntensity);

    // 最低限のアンビエント（真っ暗になるのを防ぐ）
    finalColor += OceanDeepColor * 0.03;

    // --------------------------------------------------------
    // 透明度
    // --------------------------------------------------------
    // 浅瀬の出力は背景色との合成済みなので、ブレンドで背景を二重に重ねない。
    float alpha = UseShallowWater > 0.5 ? 1.0 : saturate(OceanOpacity + fresnel * (1.0 - OceanOpacity));
    alpha = max(alpha, foamIntensity);

    return float4(finalColor, alpha);
}
