#ifndef OCEAN_FOAM_RENDER_HLSLI
#define OCEAN_FOAM_RENDER_HLSLI

Texture2D<float4> FoamHistory : register(t3); // R に保存した泡の密度を描画に使う。

/// ================================================================
/// 泡の格子座標からハッシュ値を作る
/// ================================================================
float FoamHash(float2 cell)
{
    float3 p = frac(float3(cell.xyx) * 0.1031);
    p += dot(p, p.yzx + 33.33);
    return frac((p.x + p.y) * p.z);
}

/// ================================================================
/// 近傍の格子のハッシュ値を補間して泡の模様を作る
/// ================================================================
float FoamNoise(float2 position)
{
    float2 cell = floor(position);
    float2 f = frac(position);
    f = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(FoamHash(cell), FoamHash(cell + float2(1.0, 0.0)), f.x),
                lerp(FoamHash(cell + float2(0.0, 1.0)), FoamHash(cell + 1.0), f.x), f.y);
}

/// ================================================================
/// 泡の密度と模様から海面を覆う割合を求める
/// ================================================================
float FoamCoverage(float2 xz, float coverage, float footprint)
{
    // 粗い模様と細かい模様から泡の隙間を作り、履歴の密度で覆われる割合を決める。
    float2 p = float2(dot(xz, float2(0.82, 0.57)), dot(xz, float2(-0.57, 0.82)));
    float coarse = FoamNoise(p * 2.8);
    float fine = FoamNoise(p * 9.1 + 1.7);
    fine = lerp(fine, 0.5, smoothstep(0.05, 0.17, footprint));
    float threshold = coarse * 0.68 + fine * 0.32;
    float softness = max(0.04, FoamSoftness * 0.18);
    float porous = smoothstep(threshold - softness, threshold + softness, coverage);

    // 模様が画素より小さくなったら、細部を平均の被覆率に戻す。
    return lerp(porous, coverage, smoothstep(0.14, 0.60, footprint));
}

// ワールド座標で蓄積した泡を重ね、記録範囲の端ではその場の泡だけに滑らかに戻す。
float BlendFoamHistory(float2 xz, float foam, float foamOpacity, float footprint)
{
    if (FoamHistoryEnabled <= 0.5)
        return foamOpacity;

    float2 foamUV = (xz - FoamOrigin) / FoamRegionSize;
    float2 edgeUV = min(foamUV, 1.0 - foamUV);
    float historyWeight = smoothstep(2.0, 24.0, min(edgeUV.x, edgeUV.y) * FoamRegionSize);
    if (historyWeight <= 0.0)
        return foamOpacity;

    float history = FoamHistory.SampleLevel(LinearWrap, foamUV, 0).r;
    float coverage = saturate(max(foam, history));
    if (coverage <= 0.01)
        return foamOpacity;

    return lerp(foamOpacity, FoamCoverage(xz, coverage, footprint), historyWeight);
}

#endif
