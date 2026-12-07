#include "GerstnerSurface.hlsli"

/// ================================================================
/// テクスチャ
/// ================================================================
Texture2D<float4> DisplaceMap : register(t0);   // (Dx, height, Dz, 1)
Texture2D<float4> NormalFoamMap : register(t1); // (nx, ny, nz packed, foam)
Texture2D<float2> RippleMap : register(t2); // (現在の波紋の高さ, 直前の高さ)
SamplerState LinearWrap : register(s0);
SamplerState LinearClamp : register(s1);
#include "FFTSurface.hlsli"

/// ================================================================
/// 入出力構造体
/// ================================================================
struct VSInput
{
    float3 Position : POSITION;     // グリッドの XZ 平面上の頂点（Y=0）
    float2 TexCoord : TEXCOORD0;    // グリッド UV [0,1]
};

struct VSOutput
{
    float4 SvPos : SV_POSITION;     // クリップ空間座標
    float3 WorldPos : TEXCOORD0;    // 変位後の世界座標
    float3 Normal : TEXCOORD1;      // 世界空間法線
    float Foam : TEXCOORD3;         // 泡強度
    float3 ViewDir : TEXCOORD4;     // 視線ベクトル（頂点 → カメラ）
    float4 DetailVariation : TEXCOORD5; // 細波の XZ オフセット、強さの補正、ノイズの混合率
};

/// ================================================================
/// FFT の変位と波紋を海面の頂点に適用し、描画用の法線と泡を渡す
/// ================================================================
VSOutput main(VSInput input)
{
    VSOutput output = (VSOutput) 0;

    float4 worldPos = mul(float4(input.Position, 1.0), World);
    FFTSurfaceSample surface = EvaluateFFTSurface(input.TexCoord, worldPos.xz);
    worldPos.xyz += surface.offset;
    output.WorldPos = worldPos.xyz;
    output.SvPos = mul(mul(worldPos, View), Projection);
    output.Normal = surface.normal;
    output.Foam = surface.foam;
    output.ViewDir = normalize(CameraPos - output.WorldPos);
    output.DetailVariation = surface.detailVariation;
    return output;
}
