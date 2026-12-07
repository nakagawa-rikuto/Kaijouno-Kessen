#ifndef GERSTNER_SURFACE_HLSLI
#define GERSTNER_SURFACE_HLSLI

#include "OceanNoise.hlsli"

cbuffer TransformCB : register(b0)
{
    matrix World;
    matrix View;
    matrix Projection;
    float3 CameraPos;
    float OceanSize;
    float TileScale;
    float3 LegacySwell; // FFT の長いうねりの振幅、周期数、位相速度
    float Time;
    float SpectrumGridWidth;
    float SurfaceVariation; // 常時の波に適用するノイズの強さ。0 で無効。
    float CbPad;
    float4 Waves[3]; // direction XZ, amplitude, wavenumber
    float4 Phases;
    float4 HorizontalAmplitudes;
    uint WaveEventCount;
    float3 WaveEventPadding;
    float4 WaveEvents[24];
    float4 WaveEventShape[24];
    float4 WaveEventFootprint[24]; // 進行方向 XZ と横方向の逆半幅
    float4 GerstnerPhaseSpeeds;
    float RippleFoamStrength;
    float RippleFoamThreshold;
    float2 FFTFoamDrift;
}

/// ================================================================
/// FFT と Gerstner 波で共有する波高の変化率の上限を返す
/// ================================================================
float GetSwellHeightVariation()
{
    return 0.85;
}

/// ================================================================
/// 周波数の異なるノイズを重ね、変化量とワールド座標での勾配を返す
/// ================================================================
float3 SwellNoise(float2 origin, float coarse, float fine, float blend, uint seed)
{
    if (SurfaceVariation <= 0.0)
        return 0.0;

    return SurfaceVariation * lerp(SwellValueNoise(origin, coarse, seed),
                                   SwellValueNoise(origin, fine, seed ^ 0x9e3779b9u), blend);
}

/// ================================================================
/// 波高を変化させるノイズとその勾配を求める
/// ================================================================
float3 SwellHeightNoise(float2 origin)
{
    return SwellNoise(origin, 0.050, 0.117, 0.30, 0x53a9b4c7u);
}

/// ================================================================
/// 波の位相を曲げるノイズとその勾配を求める
/// ================================================================
float3 SwellBendNoise(float2 origin)
{
    return SwellNoise(origin, 0.026, 0.056, 0.28, 0xc76e1943u);
}

/// ================================================================
/// 波ごとの位相ずれの強さと向きを求める
/// ================================================================
float GerstnerBendScale(uint index)
{
    // 短い波の位相ずれに上限を設け、2 番目の成分は逆向きにずらして波頭の並びを崩す。
    const float swellWarpLength = 14.0;
    return min(swellWarpLength * Waves[index].w, 2.6) * (index == 1 ? -1.0 : 1.0);
}

/// ================================================================
/// 位置とノイズから指定した波の位相を求める
/// ================================================================
float GerstnerPhase(uint index, float2 origin, float bend)
{
    return Waves[index].w * dot(Waves[index].xy, origin) + Phases[index] + GerstnerBendScale(index) * bend;
}

/// ================================================================
/// 指定した波の位相の XZ 勾配を求める
/// ================================================================
float2 GerstnerPhaseGradient(uint index, float2 bendGradient)
{
    return Waves[index].w * Waves[index].xy + GerstnerBendScale(index) * bendGradient;
}

/// ================================================================
/// 伝播する波の高さと XZ 勾配を求め、要求時に泡と流れも計算する
/// ================================================================
float3 EvaluateWaveEvents(float2 origin, bool sampleFoam, out float3 foamTransport, out float frontFoam)
{
    float3 displacement = 0.0;
    foamTransport = 0.0; // XZ の目標速度と波の影響度
    frontFoam = 0.0;
    [loop]
    for (uint i = 0; i < WaveEventCount; ++i)
    {
        float4 wave = WaveEvents[i];
        float2 inverseLengthAndFrequency = WaveEventShape[i].xy;
        float3 footprint = WaveEventFootprint[i].xyz;
        float2 delta = origin - wave.xy;

        // 直進波の進行距離と幅で影響範囲を判定する。
        if (footprint.z > 0.0)
        {
            float2 forward = footprint.xy;
            float2 side = float2(-forward.y, forward.x);
            float along = (dot(delta, forward) - wave.z) * inverseLengthAndFrequency.x;
            float across = dot(delta, side) * footprint.z;
            if (abs(along) >= 1.0 || abs(across) >= 1.0)
                continue;

            // 直進波の高さと進行方向・横方向の勾配を求める。
            float window = 1.0 - along * along;
            float edge = saturate((abs(across) - 0.65) / 0.35);
            float span = 1.0 - edge * edge * (3.0 - 2.0 * edge);
            float level = wave.w * window * window;
            float alongSlope = -4.0 * wave.w * along * window * inverseLengthAndFrequency.x * span;
            float crossSlope = -6.0 * edge * (1.0 - edge) * sign(across) * footprint.z / 0.35;
            displacement += float3(level * span, alongSlope * forward + level * crossSlope * side);
            if (sampleFoam)
            {
                // 直進波の前縁で泡を発生させ、進行方向と左右の外側へ運ぶ。
                float height = level * span;
                float influence = smoothstep(0.02, 0.55, height);
                float forwardSpeed = min(2.5 * height * inverseLengthAndFrequency.x + 0.28 * influence, 0.85);
                float2 carry = forward * forwardSpeed + side * (0.32 * across * influence);
                foamTransport += float3(carry * WaveEventShape[i].z, influence);
                float front = smoothstep(0.0, 0.25, along) * (1.0 - smoothstep(0.65, 0.95, along));
                frontFoam += front * smoothstep(0.08, 0.65, height);
            }
            continue;
        }

        // 波の中心からの距離で円形波の影響範囲を判定する。
        float centerSmoothing = 0.12 / inverseLengthAndFrequency.x;
        float softenedDistance = sqrt(dot(delta, delta) + centerSmoothing * centerSmoothing);
        float offset = softenedDistance - centerSmoothing - wave.z;
        float u = offset * inverseLengthAndFrequency.x;
        if (abs(u) >= 1.0)
            continue;

        // 円形波の位相と包絡から高さと勾配を求める。
        float crest, phaseSlope;
        sincos(offset * inverseLengthAndFrequency.y, phaseSlope, crest);
        float window = 1.0 - u * u;
        float amplitude = wave.w * window * window;
        float slope = -amplitude * inverseLengthAndFrequency.y * phaseSlope
                    - wave.w * (4.0 * u * window * inverseLengthAndFrequency.x) * crest;
        displacement += float3(amplitude * crest, slope * delta / softenedDistance);
        if (sampleFoam)
        {
            float steepness = amplitude * crest * inverseLengthAndFrequency.y;

            // 円形波の峰にも泡を出す。速く通過する峰で蓄積できるよう発生量を上げる。
            frontFoam += 0.9 * smoothstep(0.16, 0.72, steepness);

            // 峰の間でも波群は泡を外側へ運ぶ。中心では速度を滑らかにゼロにする。
            float influence = smoothstep(0.06, 0.75, amplitude * inverseLengthAndFrequency.y);
            float outwardSpeed = min(0.35 * influence + 0.25 * max(steepness, 0.0), 0.8);
            float2 carry = delta / softenedDistance * (WaveEventShape[i].z * outwardSpeed);
            foamTransport += float3(carry, influence);
        }
    }
    return displacement;
}

/// ================================================================
/// 伝播する波の高さと XZ 勾配を取得する
/// ================================================================
float3 EvaluateWaveEvents(float2 origin)
{
    float3 foamTransport;
    float frontFoam;
    return EvaluateWaveEvents(origin, false, foamTransport, frontFoam);
}

/// ================================================================
/// ワールド XZ 座標を海面メッシュの UV に変換する
/// ================================================================
float2 OceanUV(float2 origin)
{
    float2 axisX = World[0].xz;
    float2 axisZ = World[2].xz;
    float2 relative = origin - World[3].xz;
    float determinant = axisX.x * axisZ.y - axisX.y * axisZ.x;
    if (abs(determinant) < 1e-6)
        return float2(-1.0, -1.0);
    return float2(relative.x * axisZ.y - relative.y * axisZ.x,
                  axisX.x * relative.y - axisX.y * relative.x) / determinant + 0.5;
}

/// ================================================================
/// Gerstner の水平変位を逆算し、波を適用する前の座標を求める
/// ================================================================
float2 GerstnerOrigin(float2 worldXZ, uint iterations)
{
    float2 origin = worldXZ;
    [loop]
    for (uint iteration = 0; iteration < iterations; ++iteration)
    {
        float2 offset = 0.0;

        // 計算中の変位前座標でノイズを取り直し、描画と同じ水平変位を逆算する。
        float bend = SwellBendNoise(origin).x;
        [unroll]
        for (uint i = 0; i < 3; ++i)
            offset += Waves[i].xy * HorizontalAmplitudes[i] * cos(GerstnerPhase(i, origin, bend));

        float2 nextOrigin = worldXZ - offset;
        float2 delta = nextOrigin - origin;
        origin = nextOrigin;
        if (dot(delta, delta) < 1e-8)
            break;
    }
    return origin;
}

/// ================================================================
/// 波面までの符号付き水深を返す（波面より下で正）
/// ================================================================
float SignedWaterDepth(float3 position)
{
    float2 origin = GerstnerOrigin(position.xz, 16);
    float2 uv = OceanUV(origin);
    if (any(uv < 0.0) || any(uv > 1.0))
        return -0.02;

    float surfaceY = World[3].y;

    // 水面の上下判定にも、描画と同じ波高と位相の変化を使う。
    float bend = SwellBendNoise(origin).x;
    float heightGain = 1.0 + GetSwellHeightVariation() * SwellHeightNoise(origin).x;
    [unroll]
    for (uint i = 0; i < 3; ++i)
        surfaceY += Waves[i].z * heightGain * sin(GerstnerPhase(i, origin, bend));
    surfaceY += EvaluateWaveEvents(origin).x;
    return surfaceY - position.y;
}

#endif
