#include "Particle.hlsli"
#include "ParticleState.hlsli"

StructuredBuffer<ParticleState> gParticle : register(t0);

cbuffer ParticleView : register(b0)
{
    row_major float4x4 viewProjection;
    float3 cameraRotation;
};

struct VertexShaderInput
{
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
};

VertexShaderOutput main(VertexShaderInput input, uint instanceId : SV_InstanceID)
{
    ParticleState p = gParticle[instanceId];
    float3 sine, cosine;
    sincos(p.rotation + cameraRotation, sine, cosine);
    float3 position = input.position.xyz * p.scale;
    position.yz = float2(position.y * cosine.x - position.z * sine.x, position.y * sine.x + position.z * cosine.x);
    position.xz = float2(position.x * cosine.y + position.z * sine.y, -position.x * sine.y + position.z * cosine.y);
    position.xy = float2(position.x * cosine.z - position.y * sine.z, position.x * sine.z + position.y * cosine.z);

    VertexShaderOutput output;
    output.position = mul(float4(position + p.position * input.position.w, input.position.w), viewProjection);
    output.texcoord = input.texcoord;
    output.color = p.color;
    return output;
}
