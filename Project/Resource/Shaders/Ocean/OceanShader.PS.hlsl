#include "OceanRender.hlsli"
#include "OceanNoise.hlsli"

TextureCube<float4> EnvironmentMap : register(t4);
Texture2D<float4> SceneColor : register(t5);
Texture2D<float> SceneDepth : register(t6);
SamplerState LinearWrap : register(s0);
#include "OceanFoamRender.hlsli"

struct PSInput
{
    float4 SvPos : SV_POSITION;
    float3 WorldPos : TEXCOORD0;
    float3 Normal : TEXCOORD1;
    float Foam : TEXCOORD3;
    float3 ViewDir : TEXCOORD4;
    float4 DetailVariation : TEXCOORD5;
};

/// ================================================================
/// 方向と周波数が異なる細波を重ね、法線の勾配と泡模様の強弱を求める
/// ================================================================
float3 DetailWaves(float2 xz)
{
    // 座標の歪みと時間を反映した細波の位相を求める。
    float t = FoamTime * FoamScrollSpeed;
    float2 warp = sin(float2(dot(xz, float2(0.24, 0.15)), dot(xz, float2(-0.12, 0.31)))
                    + t * float2(-0.61, 0.45));
    float2 p = xz + warp * 1.15;
    float3 phase = float3(dot(p, float2(0.86, 0.41)),
                         dot(p, float2(-0.58, 1.37)),
                         dot(p, float2(1.92, -0.49))) - t * float3(1.7, 2.1, 2.55);

    // 画素より細かい成分を抑え、勾配と泡模様を計算する。
    float3 filter = 1.0 - smoothstep(0.55, 2.2, fwidth(phase));
    float3 crest, slope;
    sincos(phase, crest, slope);
    slope *= filter;
    float2 gradient = slope.x * float2(0.70, 0.33)
                    + slope.y * float2(-0.26, 0.56)
                    + slope.z * float2(0.30, -0.08);
    float breakup = saturate(0.54 + 0.37 * crest.x * filter.x + 0.28 * crest.y * crest.z * filter.y * filter.z);
    return float3(gradient, breakup);
}

/// ================================================================
/// 環境マップまたは空のグラデーションから反射色を取得する
/// ================================================================
float3 SkyColor(float3 direction)
{
    if (UseEnvironmentMap > 0.5)
        return EnvironmentMap.SampleLevel(LinearWrap, direction, 0).rgb;
    float elevation = sqrt(saturate(direction.y));
    return lerp(SkyColorHorizon, SkyColorZenith, elevation);
}

/// ================================================================
/// 水面を挟んだ位置関係を調べ、屈折先の色と深度を取得する
/// ================================================================
float3 ReadRefraction(PSInput input, float2 uv, float2 dimensions, float2 deviation,
                     bool viewFromBelow, out float receiverDistance, out float height, out float2 receiverXZ)
{
    receiverDistance = 1e4;
    height = 1e4;
    receiverXZ = input.WorldPos.xz;
    float3 color = OceanDeepColor;
    const float2 shift = deviation * float2(dimensions.y / dimensions.x, -1.0) * ScreenRefraction;
    float2 shiftedUV = uv + shift;

    // 先に元の画素を確認し、岸や水面より手前の物体を屈折で引き込まない。
    float originalDepth = SceneDepth.Load(int3(int2(input.SvPos.xy), 0));
    if (originalDepth < 1.0 && originalDepth > input.SvPos.z)
    {
        float3 receiver = ReconstructWorldPosition(uv, originalDepth);
        float verticalOffset = input.WorldPos.y - receiver.y;
        if (viewFromBelow ? verticalOffset < 0.0 : verticalOffset >= 0.0)
        {
            receiverDistance = length(receiver - input.WorldPos);
            height = abs(verticalOffset);
            receiverXZ = receiver.xz;
            color = SceneColor.Load(int3(int2(input.SvPos.xy), 0)).rgb;
        }
    }

    // 屈折でずらした画素を調べ、条件を満たすシーン色を採用する。
    if (all(shiftedUV > 0.0) && all(shiftedUV < 1.0))
    {
        float shiftedDepth = SceneDepth.Load(int3(int2(shiftedUV * dimensions), 0));
        if (shiftedDepth < 1.0 && shiftedDepth > input.SvPos.z)
        {
            float3 receiver = ReconstructWorldPosition(shiftedUV, shiftedDepth);
            float verticalOffset = input.WorldPos.y - receiver.y;

            // 水深と岸の輪郭は移動前の画素を使用する。
            if (viewFromBelow ? verticalOffset < 0.0 : verticalOffset >= 0.0 && receiverDistance < 1e4)
            {
                receiverXZ = receiver.xz;
                if (viewFromBelow)
                    receiverDistance = length(receiver - input.WorldPos);
                color = SceneColor.SampleLevel(LinearWrap, shiftedUV, 0).rgb;
            }
        }
    }
    return color;
}

/// ================================================================
/// Gerstner 海面の上下を判定し、屈折・反射・泡を描画する
/// ================================================================
float4 main(PSInput input) : SV_TARGET
{
    // 1 ピクセル分のワールド距離で、遠方に残す泡模様の細かさを決める。
    float foamFootprint = max(length(ddx(input.WorldPos.xz)), length(ddy(input.WorldPos.xz)));

    // 細波の間隔と強さも場所ごとに変え、反射の筋が揃うのを抑える。
    float2 detailXZ = input.WorldPos.xz + input.DetailVariation.xy;
    float3 detail = DetailWaves(detailXZ);
    if (input.DetailVariation.w > 0.0)
        detail.xy = lerp(detail.xy, WaterDetailNoiseSlope(detailXZ, FoamTime * FoamScrollSpeed), input.DetailVariation.w);
    detail.xy *= 1.0 + input.DetailVariation.z;
    float3 viewDirection = normalize(input.ViewDir);
    float3 geometryNormal = normalize(input.Normal);
    bool viewFromBelow = dot(geometryNormal, viewDirection) < 0.0;
    float3 normal = normalize(geometryNormal - float3(detail.x, 0.0, detail.y) * DetailNormalStrength);
    normal = viewFromBelow ? -normal : normal;

    // シーン深度を参照する画面 UV と入射角を求める。
    uint width, height;
    SceneDepth.GetDimensions(width, height);
    float2 dimensions = float2(width, height);
    float2 uv = input.SvPos.xy / dimensions;
    float depth, bottomHeight;
    float2 receiverXZ;
    float cosIncident = saturate(dot(normal, viewDirection));

    // 水中から見上げたときの全反射・透過・反射を評価する。
    if (viewFromBelow)
    {
        const float waterIOR = 1.333;
        float3 reflected = reflect(-viewDirection, normal);
        float3 waterReflection = UnderwaterColor * (0.80 + 0.40 * detail.z + 0.24 * saturate(-reflected.y));
        float3 transmitted = refract(-viewDirection, normal, waterIOR);
        if (dot(transmitted, transmitted) < 1e-5)
            return float4(waterReflection, 1.0);

        float2 deviation = mul(transmitted + viewDirection, (float3x3) WaterView).xy;
        float3 scene = ReadRefraction(input, uv, dimensions, deviation, true, depth, bottomHeight, receiverXZ);
        float3 sky = depth < 1e4 ? scene : SkyColor(transmitted);
        float cosTransmitted = sqrt(saturate(1.0 - waterIOR * waterIOR * (1.0 - cosIncident * cosIncident)));
        float s = (waterIOR * cosIncident - cosTransmitted) / max(waterIOR * cosIncident + cosTransmitted, 1e-4);
        float p = (cosIncident - waterIOR * cosTransmitted) / max(cosIncident + waterIOR * cosTransmitted, 1e-4);
        return float4(lerp(sky, waterReflection, saturate(0.5 * (s * s + p * p))), 1.0);
    }

    // 水面上から見た屈折色に水深による吸収と集光模様を適用する。
    float2 deviation = mul(normal, (float3x3) WaterView).xy;
    float3 bottom = ReadRefraction(input, uv, dimensions, deviation * 0.6, false, depth, bottomHeight, receiverXZ);
    float shallow = exp(-0.65 * bottomHeight);
    float crest = smoothstep(-0.6, 0.9, input.WorldPos.y - WaterSurfaceY);
    float3 water = lerp(OceanDeepColor, OceanShallowColor, saturate(0.12 + 0.58 * shallow + 0.20 * crest));
    float caustics = CausticsPattern(receiverXZ) * CausticsStrength * exp(-0.45 * bottomHeight);
    bottom *= 1.0 + caustics * float3(0.45, 0.85, 1.0);
    float clarity = depth < 1e4 ? exp(-max(0.025, WaterAbsorption) * depth) : 0.0;
    float3 color = lerp(water, bottom * lerp(1.0, float3(0.55, 0.90, 0.91), saturate(depth * 0.5)), clarity);

    // 空の反射、太陽の反射光、波頭を透過する光を加える。
    float fresnelBias = saturate(FresnelBias);
    float fresnel = fresnelBias + (1.0 - fresnelBias) * pow(1.0 - cosIncident, 5.0);
    color = lerp(color, SkyColor(reflect(-viewDirection, normal)), fresnel * 0.78);
    float3 toSun = SunDirection * rsqrt(max(dot(SunDirection, SunDirection), 1e-5));
    float3 halfVector = toSun + viewDirection;
    halfVector *= rsqrt(max(dot(halfVector, halfVector), 1e-5));
    float sun = pow(saturate(dot(normal, halfVector)), lerp(170.0, 18.0, saturate(OceanRoughness)));
    color += SunColor * (0.27 * sun * SunPower * saturate(dot(normal, toSun))
                      + SSSStrength * crest * pow(saturate(dot(-viewDirection, toSun)), 3.0) * OceanShallowColor);

    // 波頭と岸辺の泡を求め、模様と距離で強さを調整する。
    float shore = smoothstep(0.01, 0.12, depth) * (1.0 - smoothstep(0.15, 0.58, bottomHeight));
    float foam = saturate(input.Foam + shore * 0.65);
    float breakup = smoothstep(0.30, 0.30 + max(0.05, FoamSoftness * 0.45), detail.z);
    float detailFade = 1.0 - smoothstep(60.0, 160.0, length(input.ViewDir));
    float foamOpacity = foam * breakup * detailFade;

    foamOpacity = BlendFoamHistory(input.WorldPos.xz, foam, foamOpacity, foamFootprint);
    color = lerp(color, FoamColor, foamOpacity);
    return float4(color, 1.0);
}
