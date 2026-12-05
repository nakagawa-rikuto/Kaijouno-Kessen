
#include "GerstnerSurface.hlsli"

/// ================================================================
/// テクスチャ
/// ================================================================
Texture2D<float4> DisplaceMap : register(t0);   // (Dx, height, Dz, 1)
Texture2D<float4> NormalFoamMap : register(t1); // (nx, ny, nz packed, foam)
Texture2D<float2> RippleMap : register(t2); // (height, 0)
SamplerState LinearWrap : register(s0);
SamplerState LinearClamp : register(s1);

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
    float2 UV : TEXCOORD2;          // テクスチャ UV
    float Foam : TEXCOORD3;         // 泡強度
    float3 ViewDir : TEXCOORD4;     // 視線ベクトル（頂点 → カメラ）
};

/// ================================================================
/// メイン
/// ================================================================
VSOutput main(VSInput input)
{
    VSOutput output = (VSOutput) 0;

    // メッシュの拡縮と、実空間単位で計算した FFT の変位を分ける。
    float3 meshX = mul(float3(1, 0, 0), (float3x3) World);
    float3 meshY = mul(float3(0, 1, 0), (float3x3) World);
    float3 meshZ = mul(float3(0, 0, 1), (float3x3) World);
    float2 axisSize = max(float2(length(meshX), length(meshZ)), 1e-4);
    float3 axisX = meshX / axisSize.x;
    float3 axisY = meshY / max(length(meshY), 1e-4);
    float3 axisZ = meshZ / axisSize.y;
    float4 worldPos = mul(float4(input.Position, 1.0), World);

    // ワールド座標のノイズでサンプル位置を曲げ、FFT タイルごとの波頭をずらす。
    float3 heightNoise = SwellHeightNoise(worldPos.xz);
    float3 bend = SwellBendNoise(worldPos.xz);
    float2 warp = SwellWarpLength * float2(bend.x, -heightNoise.x);
    // ワールド単位のずれをメッシュの UV に換算する。
    float2 surfaceUV = input.TexCoord + warp / axisSize;
    float2 uv = surfaceUV * TileScale;
    float4 displace = DisplaceMap.SampleLevel(LinearWrap, uv, 0);
    float4 normalFoam = NormalFoamMap.SampleLevel(LinearWrap, uv, 0);
    float heightGain = 1.0 + SwellHeightVariation * heightNoise.x;

    // FFT の変位に重ねる長いうねりも、同じサンプル位置のずれと波高倍率を使う。
    float cycles = max(round(LegacySwell.y), 1.0);
    float2 wave1 = 6.28318530 * float2(cycles, round(cycles * 0.37));
    float2 wave2 = 6.28318530 * float2(-round(cycles * 0.52), max(round(cycles * 0.77), 1.0));
    float phase1 = dot(wave1, surfaceUV) - Time * LegacySwell.z;
    float phase2 = dot(wave2, surfaceUV) - Time * LegacySwell.z * 0.73;
    float sin1, cos1, sin2, cos2;
    sincos(phase1, sin1, cos1);
    sincos(phase2, sin2, cos2);
    float height = displace.y + LegacySwell.x * (sin1 + 0.5 * sin2);
    worldPos.xyz += displace.x * axisX + (height * heightGain) * axisY + displace.z * axisZ;

    output.WorldPos = worldPos.xyz;

    // ビュー・プロジェクション変換
    float4 viewPos = mul(worldPos, View);
    output.SvPos = mul(viewPos, Projection);

    // 法線をアンパック（[0,1] → [-1,1]）
    float3 normal = normalFoam.rgb * 2.0 - 1.0;
    float2 fftSlopeScale = SpectrumGridWidth * TileScale / axisSize;
    float2 swellSlope = LegacySwell.x * (wave1 * cos1 + 0.5 * wave2 * cos2) / axisSize;
    float2 baseNormal = normal.xz * fftSlopeScale - normal.y * swellSlope;
    // サンプル位置の歪みと波高倍率の勾配で法線を補正し、反射を変位後の波頭に合わせる。
    float2 warpNormal = SwellWarpLength * (bend.yz * baseNormal.x - heightNoise.yz * baseNormal.y);
    float2 heightNormal = heightGain * warpNormal - (normal.y * height * SwellHeightVariation) * heightNoise.yz;
    float2 horizontalNormal = heightGain * baseNormal + float2(dot(heightNormal, axisX.xz), dot(heightNormal, axisZ.xz));
    output.Normal = normalize(horizontalNormal.x * axisX + normal.y * axisY + horizontalNormal.y * axisZ);

    // 変位と同じ UV の泡を使い、波高倍率で強弱を付ける。
    output.Foam = saturate(normalFoam.a * heightGain);

    // テクスチャ UV（タイリングなし版もPSに渡す）
    output.UV = input.TexCoord;

    // 視線ベクトル
    output.ViewDir = normalize(CameraPos - output.WorldPos);

    return output;
}
