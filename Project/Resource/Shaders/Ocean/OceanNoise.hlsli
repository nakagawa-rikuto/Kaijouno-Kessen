#ifndef OCEAN_NOISE_HLSLI
#define OCEAN_NOISE_HLSLI

/// ================================================================
/// 格子点の座標とシードをハッシュしてノイズ値を返す
/// ================================================================
float SwellNoiseCorner(int2 cell, uint seed)
{
    uint hash = (uint) cell.x * 0x8da6b343u ^ (uint) cell.y * 0xd8163841u ^ seed;
    hash = (hash ^ (hash >> 16)) * 0x7feb352du;
    hash = (hash ^ (hash >> 15)) * 0x846ca68bu;
    hash ^= hash >> 16;
    return (hash & 0xffffu) * (2.0 / 65535.0) - 1.0;
}

/// ================================================================
/// 格子点を滑らかに補間してノイズ値とワールド XZ の勾配を求める
/// ================================================================
float3 SwellValueNoise(float2 origin, float frequency, uint seed)
{
    // 対象の格子と補間の重みを求める。
    float2 p = origin * frequency;
    int2 cell = (int2) floor(p);
    float2 f = p - (float2) cell;
    float2 weight = f * f * (3.0 - 2.0 * f);
    float2 slope = 6.0 * f * (1.0 - f) * frequency;

    // 周囲の格子点をサンプリングし、値と勾配を補間する。
    float a = SwellNoiseCorner(cell, seed);
    float b = SwellNoiseCorner(cell + int2(1, 0), seed);
    float c = SwellNoiseCorner(cell + int2(0, 1), seed);
    float d = SwellNoiseCorner(cell + int2(1, 1), seed);
    float low = lerp(a, b, weight.x);
    float high = lerp(c, d, weight.x);
    return float3(lerp(low, high, weight.y),
                  slope.x * lerp(b - a, d - c, weight.y), slope.y * (high - low));
}

/// ================================================================
/// 異なる方向に進む細波の勾配を合成し、画素より細かな成分を弱める
/// ================================================================
float2 WaterDetailNoiseSlope(float2 worldXZ, float time)
{
    // 画素が覆う範囲を見積もり、２種類の細波を距離に応じて弱める。
    float footprint = max(length(ddx(worldXZ)), length(ddy(worldXZ)));
    float2 broad = SwellValueNoise(worldXZ - time * float2(1.7, 0.8), 0.19, 0x74ad1e3bu).yz;
    float2 fine = SwellValueNoise(worldXZ - time * float2(-0.9, 1.3), 0.43, 0x6bb0550du).yz;
    return broad * (1.85 * (1.0 - smoothstep(1.8, 5.0, footprint)))
         + fine * (0.65 * (1.0 - smoothstep(0.7, 2.2, footprint)));
}

#endif
