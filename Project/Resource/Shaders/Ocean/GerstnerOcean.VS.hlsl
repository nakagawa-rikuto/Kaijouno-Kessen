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
    float4 DetailVariation : TEXCOORD5;
};

/// ================================================================
/// Gerstner 波で頂点を変位させ、法線・泡・細波の情報を渡す
/// ================================================================
VSOutput main(VSInput input)
{
    // 頂点をワールド座標に変換し、変位前の基準水位を設定する。
    float3 position = mul(float4(input.Position, 1.0), World).xyz;
    position.y = World[3].y;
    float2 origin = position.xz;

    // 変位前のワールド座標でノイズを評価し、波頭の位置と高さを場所ごとに変える。
    float3 bend = SwellBendNoise(origin);
    float3 heightNoise = SwellHeightNoise(origin) * GetSwellHeightVariation();
    float heightGain = 1.0 + heightNoise.x;
    float3 tangentX = float3(1.0, 0.0, 0.0);
    float3 tangentZ = float3(0.0, 0.0, 1.0);

    // 常時波の変位を重ね、法線に使う接線を求める。
    [unroll]
    for (uint i = 0; i < 3; ++i)
    {
        float4 wave = Waves[i];
        float2 direction = wave.xy;
        float crest, slope;
        sincos(GerstnerPhase(i, origin, bend.x), crest, slope);
        position.xz += direction * (HorizontalAmplitudes[i] * slope);
        position.y += wave.z * heightGain * crest;

        // 位相と波高の勾配を接線に反映し、揺らぎに沿って法線を傾ける。
        float2 phaseGradient = GerstnerPhaseGradient(i, bend.yz);
        float2 horizontalDerivative = -direction * (HorizontalAmplitudes[i] * crest);
        float2 heightGradient = wave.z * (heightGain * slope * phaseGradient + crest * heightNoise.yz);
        tangentX += float3(horizontalDerivative.x * phaseGradient.x, heightGradient.x, horizontalDerivative.y * phaseGradient.x);
        tangentZ += float3(horizontalDerivative.x * phaseGradient.y, heightGradient.y, horizontalDerivative.y * phaseGradient.y);
    }

    // イベントで発生した波の高さと勾配を適用する。
    float3 localWave = EvaluateWaveEvents(origin);
    tangentX.y += localWave.y;
    tangentZ.y += localWave.z;
    position.y += localWave.x;

    // 頂点と法線をピクセルシェーダー用の出力にまとめる。
    VSOutput output;
    output.SvPos = mul(mul(float4(position, 1.0), View), Projection);
    output.WorldPos = position;
    output.Normal = normalize(cross(tangentZ, tangentX));

    // 波頭の水平方向の圧縮から、その場で発生する泡の強さを求める。
    float compression = 1.0 - (tangentX.x * tangentZ.z - tangentX.z * tangentZ.x);
    output.Foam = 0.65 * heightGain * smoothstep(0.28, 0.55, compression)
                + 0.55 * smoothstep(0.1, 0.65, localWave.x) * smoothstep(0.15, 0.65, length(localWave.yz));
    output.ViewDir = CameraPos - position;

    // 細波の反射にも同じノイズを渡す。
    output.DetailVariation = float4(7.0 * float2(bend.x, -heightNoise.x), 0.75 * heightNoise.x, SurfaceVariation);
    return output;
}
