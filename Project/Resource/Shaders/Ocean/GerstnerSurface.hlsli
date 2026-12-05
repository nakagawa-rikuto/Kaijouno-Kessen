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
    float3 LegacySwell;
    float Time;
    float SpectrumGridWidth;
    float2 CbPad;
    float4 Waves[3]; // direction XZ, amplitude, wavenumber
    float4 Phases;
    float4 HorizontalAmplitudes;
    uint WaveEventCount;
    float3 WaveEventPadding;
    float4 WaveEvents[24];
    float4 WaveEventShape[24];
    float4 WaveEventFootprint[24]; // 進行方向 XZ と横方向の逆半幅
}

float GerstnerPhase(uint index, float2 origin)
{
    return Waves[index].w * dot(Waves[index].xy, origin) + Phases[index];
}

// コンパクトな波群を世界座標で伝播させ、波紋の繰り返しを防ぐ。
// 戻り値は高さと XZ 方向の勾配。水位線でも同じ高さを評価する。
float3 EvaluateWaveEvents(float2 origin)
{
    float3 displacement = 0.0;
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
    }
    return displacement;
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

// Gerstner の水平移動を逆算して、指定点の波面までの符号付き距離を得る。
float SignedWaterDepth(float3 position)
{
    float2 origin = position.xz;
    [loop]
    for (uint iteration = 0; iteration < 16; ++iteration)
    {
        float2 offset = 0.0;
        [unroll]
        for (uint i = 0; i < 3; ++i)
            offset += Waves[i].xy * HorizontalAmplitudes[i] * cos(GerstnerPhase(i, origin));

        float2 nextOrigin = position.xz - offset;
        float2 delta = nextOrigin - origin;
        origin = nextOrigin;
        if (dot(delta, delta) < 1e-8)
            break;
    }

    float2 uv = OceanUV(origin);
    if (any(uv < 0.0) || any(uv > 1.0))
        return -0.02;

    float surfaceY = World[3].y;
    [unroll]
    for (uint i = 0; i < 3; ++i)
        surfaceY += Waves[i].z * sin(GerstnerPhase(i, origin));
    surfaceY += EvaluateWaveEvents(origin).x;
    return surfaceY - position.y;
}

#endif
