#include "GerstnerSurface.hlsli"

struct VSInput
{
    float3 Position : POSITION;
    float2 TexCoord : TEXCOORD0;
};

struct VSOutput
{
    float4 SvPos : SV_POSITION;
    float3 WorldPos : TEXCOORD0;
    float3 Normal : TEXCOORD1;
    float Foam : TEXCOORD3;
    float3 ViewDir : TEXCOORD4;
};

VSOutput main(VSInput input)
{
    float3 position = mul(float4(input.Position, 1.0), World).xyz;
    position.y = World[3].y;
    float2 origin = position.xz;
    float3 tangentX = float3(1.0, 0.0, 0.0);
    float3 tangentZ = float3(0.0, 0.0, 1.0);

    [unroll]
    for (uint i = 0; i < 3; ++i)
    {
        float4 wave = Waves[i];
        float2 direction = wave.xy;
        float crest, slope;
        sincos(GerstnerPhase(i, origin), crest, slope);
        position.xz += direction * (HorizontalAmplitudes[i] * slope);
        position.y += wave.z * crest;

        float2 horizontalDerivative = -direction * (HorizontalAmplitudes[i] * crest);
        float3 derivative = wave.w * float3(horizontalDerivative.x, wave.z * slope, horizontalDerivative.y);
        tangentX += derivative * direction.x;
        tangentZ += derivative * direction.y;
    }

    float3 localWave = EvaluateWaveEvents(origin);
    tangentX.y += localWave.y;
    tangentZ.y += localWave.z;
    position.y += localWave.x;

    VSOutput output;
    output.SvPos = mul(mul(float4(position, 1.0), View), Projection);
    output.WorldPos = position;
    output.Normal = normalize(cross(tangentZ, tangentX));
    float compression = 1.0 - (tangentX.x * tangentZ.z - tangentX.z * tangentZ.x);
    output.Foam = 0.65 * smoothstep(0.28, 0.55, compression)
                + 0.55 * smoothstep(0.1, 0.65, localWave.x) * smoothstep(0.15, 0.65, length(localWave.yz));
    output.ViewDir = CameraPos - position;
    return output;
}
