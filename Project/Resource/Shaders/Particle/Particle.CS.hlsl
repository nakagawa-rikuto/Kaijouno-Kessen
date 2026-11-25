#include "ParticleState.hlsli"

cbuffer ParticleStep : register(b0)
{
    uint count;
    float deltaTime;
    uint flags;
    uint seed;
    float3 acceleration;
    float damping;
    float3 followOffset;
    float billboardSpeed;
    float4 emitterRotation;
    float4 rotationDelta;
    float swirlingSpeed;
    float expansionRate;
    float rotationInfluence;
    float gravity;
    float3 rotationMin;
    float paddingMin;
    float3 rotationMax;
    float paddingMax;
    float4 startColor;
    float4 endColor;
    float3 startScale;
    float paddingStart;
    float3 endScale;
    float paddingEnd;
};

StructuredBuffer<ParticleState> previousParticles : register(t0);
StructuredBuffer<uint> sources : register(t1);
StructuredBuffer<ParticleState> spawnedParticles : register(t2);
RWStructuredBuffer<ParticleState> particles : register(u0);

struct CurveKey
{
    float time;
    float4 value;
};

struct UpdateProgram
{
    uint count;
    uint colorCount;
    uint scaleCount;
    uint modules[11];
    CurveKey colorKeys[8];
    CurveKey scaleKeys[8];
};

StructuredBuffer<UpdateProgram> updateProgram : register(t3);

float Random01(uint value)
{
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    value *= 0x846ca68bu;
    return float((value ^ (value >> 16)) >> 8) / 16777216.0f;
}

float3 RotateVector(float3 v, float4 q)
{
    float3 t = 2.0f * cross(q.xyz, v);
    return v + q.w * t + cross(q.xyz, t);
}

CurveKey ReadCurveKey(bool color, uint index)
{
    if (color)
        return updateProgram[0].colorKeys[index];
    return updateProgram[0].scaleKeys[index];
}

float4 EvaluateCurve(bool color, float time)
{
    uint length = color ? updateProgram[0].colorCount : updateProgram[0].scaleCount;
    CurveKey left = ReadCurveKey(color, 0);
    if (time <= left.time)
        return left.value;

    for (uint i = 1; i < length; ++i)
    {
        CurveKey right = ReadCurveKey(color, i);
        if (time <= right.time)
            return lerp(left.value, right.value, saturate((time - left.time) / (right.time - left.time)));
        left = right;
    }
    return left.value;
}

void UpdateRotation(inout ParticleState p, uint index)
{
    float3 rotationSpeed = rotationMin;
    if ((flags & 8u) != 0)
    {
        uint key = seed + index * 3u;
        float3 ratio = float3(Random01(key), Random01(key + 1u), Random01(key + 2u));
        rotationSpeed = lerp(rotationMin, rotationMax, ratio);
    }
    p.rotation += rotationSpeed * deltaTime;
}

void Swirl(inout ParticleState p, float progress)
{
    float angle = p.age * swirlingSpeed;
    float3 offset = float3(cos(angle), sin(angle * 1.3f) * 0.5f, sin(angle));
    p.position += RotateVector(offset * (expansionRate * progress), emitterRotation) * deltaTime;
}

void ApplyRotationInfluence(inout ParticleState p)
{
    float3 velocity = RotateVector(p.velocity * rotationInfluence, rotationDelta);
    p.position += velocity * deltaTime * 0.3f;
}

void ApplyModule(inout ParticleState p, uint module, uint index, float progress)
{
    // Keep these values in sync with ParticleUpdateModule.
    switch (module)
    {
    case 0: p.velocity.y += gravity * deltaTime; break;
    case 1: p.velocity += acceleration * deltaTime; break;
    case 2: p.position += p.velocity * deltaTime; break;
    case 3: UpdateRotation(p, index); break;
    case 4: p.color = EvaluateCurve(true, progress); break;
    case 5: p.scale = EvaluateCurve(false, progress).xyz; break;
    case 6: p.position += followOffset; break;
    case 7: p.velocity *= damping; break;
    case 8: Swirl(p, progress); break;
    case 9: ApplyRotationInfluence(p); break;
    case 10: p.rotation.z += billboardSpeed * deltaTime; break;
    }
}

[numthreads(64, 1, 1)]
void main(uint3 thread : SV_DispatchThreadID)
{
    uint index = thread.x;
    if (index >= count)
        return;

    uint source = sources[index];
    ParticleState p;
    if ((source & 0x80000000u) != 0)
        p = spawnedParticles[source & 0x7fffffffu];
    else
        p = previousParticles[source];

    p.age += deltaTime;
    float progress = p.age / p.lifetime;
    if ((flags & 64u) != 0)
    {
        for (uint i = 0; i < updateProgram[0].count; ++i)
            ApplyModule(p, updateProgram[0].modules[i], index, progress);
    }
    else
    {
        p.velocity.y += gravity * deltaTime;
        p.velocity += acceleration * deltaTime;
        p.position += p.velocity * deltaTime;
        if ((flags & 4u) != 0)
            UpdateRotation(p, index);
        if ((flags & 1u) != 0)
            p.color = lerp(startColor, endColor, saturate(progress));
        if ((flags & 2u) != 0)
            p.scale = lerp(startScale, endScale, saturate(progress));
        p.position += followOffset;
        p.velocity *= damping;
        if ((flags & 16u) != 0)
            Swirl(p, progress);
        if ((flags & 32u) != 0)
            ApplyRotationInfluence(p);
        p.rotation.z += billboardSpeed * deltaTime;
    }
    particles[index] = p;
}
