#include "GerstnerSurface.hlsli"

cbuffer FoamStep : register(b1)
{
    float2 CurrentOrigin; // 今回書き込む領域のワールド XZ 原点
    float2 PreviousOrigin; // 読み込む履歴のワールド XZ 原点
    float RegionSize;
    float DeltaTime;
    float HalfLife;
    uint HasHistory;
    float PreviousRegionSize;
}

// R は泡の密度、GB は密度を掛けた XZ の速度。泡の薄いセルが補間後の速度に与える影響を抑える。
Texture2D<float4> PreviousFoam : register(t0);
Texture2D<float4> DisplaceMap : register(t1);
Texture2D<float4> NormalFoamMap : register(t2);
Texture2D<float2> RippleMap : register(t3);
RWTexture2D<float4> NextFoam : register(u0);
SamplerState LinearClamp : register(s0);
SamplerState LinearWrap : register(s1);

#include "FFTSurface.hlsli"

/// ================================================================
/// 泡の密度と運動量を読み取り、履歴範囲の外ではゼロを返す
/// ================================================================
float3 ReadFoam(float2 uv)
{
    // 記録範囲の外側は泡の密度と運動量をゼロとして扱う。
    if (any(uv < 0.0) || any(uv > 1.0))
        return 0.0;
    return PreviousFoam.SampleLevel(LinearClamp, uv, 0).xyz;
}

/// ================================================================
/// 上下左右の泡のサンプルを平均する
/// ================================================================
float3 ReadFoamNeighbors(float2 uv, float2 texel)
{
    return (ReadFoam(uv + float2(texel.x, 0.0)) + ReadFoam(uv - float2(texel.x, 0.0))
          + ReadFoam(uv + float2(0.0, texel.y)) + ReadFoam(uv - float2(0.0, texel.y))) * 0.25;
}

/// ================================================================
/// 泡の発生・移動・減衰を計算し、次の履歴テクスチャに書き込む
/// ================================================================
void UpdateFoamCell(uint2 id, bool useFFT)
{
    uint width, height;
    NextFoam.GetDimensions(width, height);
    if (id.x >= width || id.y >= height)
        return;

    float2 worldXZ = CurrentOrigin + (float2(id) + 0.5) * (RegionSize / float2(width, height));

    // 泡は変位後のワールド座標で記録し、波の計算には変位前の座標を使う。
    float2 origin = useFFT ? worldXZ : GerstnerOrigin(worldXZ, 4);
    float2 oceanUV = OceanUV(origin);
    if (any(oceanUV < 0.0) || any(oceanUV > 1.0))
    {
        NextFoam[id] = 0.0;
        return;
    }

    float3 foamTransport;
    float2 ambientFlow = 0.0;
    float source;
    if (useFFT)
    {
        // 描画と同じ波頭・波紋を使い、水平変位を戻して発生位置を合わせる。
        FFTSurfaceSample surface = EvaluateFFTSurface(oceanUV, origin);
        origin -= surface.offset.xz;
        surface = EvaluateFFTSurface(saturate(OceanUV(origin)), origin);
        source = surface.foam;
        foamTransport = float3(surface.rippleFlow * surface.rippleFoam, surface.rippleFoam);
        ambientFlow = FFTFoamDrift;
    }
    else
    {
        float frontFoam;
        float3 localWave = EvaluateWaveEvents(origin, true, foamTransport, frontFoam);

        // 頂点シェーダーと同じ位相・波高で圧縮を評価し、見えている波頭に泡を発生させる。
        float3 bend = SwellBendNoise(origin);
        float heightGain = 1.0 + GetSwellHeightVariation() * SwellHeightNoise(origin).x;
        float2 tangentX = float2(1.0, 0.0);
        float2 tangentZ = float2(0.0, 1.0);
        [unroll]
        for (uint i = 0; i < 3; ++i)
        {
            float2 direction = Waves[i].xy;
            float crest = sin(GerstnerPhase(i, origin, bend.x));
            float steepness = Waves[i].w * HorizontalAmplitudes[i];
            float2 derivative = -direction * (HorizontalAmplitudes[i] * crest);
            float2 phaseGradient = GerstnerPhaseGradient(i, bend.yz);
            tangentX += derivative * phaseGradient.x;
            tangentZ += derivative * phaseGradient.y;
            ambientFlow += direction * (HorizontalAmplitudes[i] * GerstnerPhaseSpeeds[i] * (crest + 0.5 * steepness));
        }

        float compression = 1.0 - (tangentX.x * tangentZ.y - tangentX.y * tangentZ.x);
        float whitecap = 0.65 * heightGain * smoothstep(0.28, 0.55, compression);
        float disturbed = 0.55 * smoothstep(0.1, 0.65, localWave.x) * smoothstep(0.15, 0.65, length(localWave.yz));
        source = max(whitecap + disturbed, frontFoam);
    }

    // 波の影響を受ける間は目標速度に近づけ、波が離れたあとは速度を減衰させる。
    float waveCoupling = 1.0 - exp(-10.0 * saturate(foamTransport.z) * DeltaTime);
    float momentumDecay = exp2(-DeltaTime / 0.9);
    float2 targetVelocity = foamTransport.xy / max(1.0, foamTransport.z);
    float3 history = 0.0;
    if (HasHistory != 0)
    {
        // 泡は波から受けた速度を持ち越し、波の通過後も流れながら減速する。
        float2 previousUV = (worldXZ - PreviousOrigin) / PreviousRegionSize;
        float2 texel = 1.0 / float2(width, height);
        float3 nearby = ReadFoam(previousUV);

        // 泡の先端の外側でも、隣接する泡の速度を使って流入を追跡する。
        if (nearby.x < 0.05)
            nearby += ReadFoamNeighbors(previousUV, texel);
        float2 carriedVelocity = nearby.yz / max(nearby.x, 0.001);
        float2 flow = ambientFlow + lerp(carriedVelocity * momentumDecay, targetVelocity, waveCoupling);
        previousUV -= flow * (DeltaTime / PreviousRegionSize);
        history = ReadFoam(previousUV);

        // 移流した密度と運動量を周囲に少しずつ分散させる。
        history = lerp(history, ReadFoamNeighbors(previousUV, texel), 1.0 - exp(-4.0 * DeltaTime));
    }

    // 密度と運動量を同じ割合で減らし、新しい泡には発生地点の流れを与える。
    history *= exp2(-DeltaTime / HalfLife);
    history.yz = lerp(history.yz * momentumDecay, history.x * targetVelocity, waveCoupling);
    float deposit = (1.0 - history.x) * (1.0 - exp(-3.0 * source * DeltaTime));
    NextFoam[id] = float4(history + float3(deposit, deposit * targetVelocity), 0.0);
}

[numthreads(8, 8, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    UpdateFoamCell(id.xy, false);
}

[numthreads(8, 8, 1)]
void FFTMain(uint3 id : SV_DispatchThreadID)
{
    UpdateFoamCell(id.xy, true);
}
