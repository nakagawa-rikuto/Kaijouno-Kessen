#ifndef GERSTNER_SURFACE_HLSLI
#define GERSTNER_SURFACE_HLSLI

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
}

static const float SwellHeightVariation = 0.55; // 波高の変化率の上限
static const float SwellWarpLength = 6.0; // 波頭をずらす各軸の距離の上限（ワールド単位）

// 波数と向きの異なる成分を重ね、ノイズの値とワールド XZ の勾配を得る。
// 波高と位相の変化を法線にも反映できるよう、勾配を解析的に求める。
float3 SwellNoise(float2 origin, float2 waveA, float2 waveB, float2 phases, float blend)
{
    if (SurfaceVariation <= 0.0)
        return 0.0;

    float a, da, b, db;
    sincos(dot(waveA, origin) + phases.x, a, da);
    sincos(dot(waveB, origin) + phases.y, b, db);
    return SurfaceVariation * lerp(float3(a, da * waveA), float3(b, db * waveB), blend);
}

float3 SwellHeightNoise(float2 origin)
{
    return SwellNoise(origin, float2(0.085, 0.052), float2(-0.117, 0.072), float2(0.7, 2.1), 0.35);
}

float3 SwellBendNoise(float2 origin)
{
    return SwellNoise(origin, float2(0.041, -0.095), float2(0.138, 0.038), float2(1.3, -0.5), 0.4);
}

float GerstnerBendScale(uint index)
{
    // 短い波の位相ずれに上限を設け、2 番目の成分は逆向きにずらして波頭の並びを崩す。
    return min(SwellWarpLength * Waves[index].w, 1.35) * (index == 1 ? -1.0 : 1.0);
}

float GerstnerPhase(uint index, float2 origin, float bend)
{
    return Waves[index].w * dot(Waves[index].xy, origin) + Phases[index] + GerstnerBendScale(index) * bend;
}

float2 GerstnerPhaseGradient(uint index, float2 bendGradient)
{
    return Waves[index].w * Waves[index].xy + GerstnerBendScale(index) * bendGradient;
}

// コンパクトな波群を世界座標で伝播させ、波紋の繰り返しを防ぐ。
// 戻り値は高さと XZ 方向の勾配。水位線でも同じ高さを評価する。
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
        if (footprint.z > 0.0)
        {
            float2 forward = footprint.xy;
            float2 side = float2(-forward.y, forward.x);
            float along = (dot(delta, forward) - wave.z) * inverseLengthAndFrequency.x;
            float across = dot(delta, side) * footprint.z;
            if (abs(along) >= 1.0 || abs(across) >= 1.0)
                continue;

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

        float centerSmoothing = 0.12 / inverseLengthAndFrequency.x;
        float softenedDistance = sqrt(dot(delta, delta) + centerSmoothing * centerSmoothing);
        float offset = softenedDistance - centerSmoothing - wave.z;
        float u = offset * inverseLengthAndFrequency.x;
        if (abs(u) >= 1.0)
            continue;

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

float3 EvaluateWaveEvents(float2 origin)
{
    float3 foamTransport;
    float frontFoam;
    return EvaluateWaveEvents(origin, false, foamTransport, frontFoam);
}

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

// Gerstner の水平移動を逆算して、指定点の波面までの符号付き距離を得る。
float SignedWaterDepth(float3 position)
{
    float2 origin = GerstnerOrigin(position.xz, 16);
    float2 uv = OceanUV(origin);
    if (any(uv < 0.0) || any(uv > 1.0))
        return -0.02;

    float surfaceY = World[3].y;
    // 水面の上下判定にも、描画と同じ波高と位相の変化を使う。
    float bend = SwellBendNoise(origin).x;
    float heightGain = 1.0 + SwellHeightVariation * SwellHeightNoise(origin).x;
    [unroll]
    for (uint i = 0; i < 3; ++i)
        surfaceY += Waves[i].z * heightGain * sin(GerstnerPhase(i, origin, bend));
    surfaceY += EvaluateWaveEvents(origin).x;
    return surfaceY - position.y;
}

#endif
