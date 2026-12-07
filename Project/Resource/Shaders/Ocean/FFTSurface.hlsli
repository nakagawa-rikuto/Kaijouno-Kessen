#ifndef FFT_SURFACE_HLSLI
#define FFT_SURFACE_HLSLI

struct FFTSurfaceSample
{
    float3 offset;
    float3 normal;
    float foam;
    float4 detailVariation;
    float rippleFoam;
    float2 rippleFlow;
    float2 orbitalOffset;
};

FFTSurfaceSample EvaluateFFTSurface(float2 meshUV, float2 worldXZ)
{
    // 波形を折り返さずに曲げられるよう、FFT の座標には緩やかなノイズを使う。
    const float warpLength = 10.5;
    const float2 crossAxisX = float2(0.6, 0.8);
    const float2 crossAxisZ = float2(-0.8, 0.6);

    // メッシュの拡縮と、実空間単位で計算した FFT の変位を分ける。
    float3 meshX = mul(float3(1, 0, 0), (float3x3) World);
    float3 meshY = mul(float3(0, 1, 0), (float3x3) World);
    float3 meshZ = mul(float3(0, 0, 1), (float3x3) World);
    float2 axisSize = max(float2(length(meshX), length(meshZ)), 1e-4);
    float3 axisX = meshX / axisSize.x;
    float3 axisY = meshY / max(length(meshY), 1e-4);
    float3 axisZ = meshZ / axisSize.y;
    FFTSurfaceSample output;

    // ワールド座標のノイズでサンプル位置を曲げ、FFT タイルごとの波頭をずらす。
    float3 heightNoise = SwellHeightNoise(worldXZ);
    float3 warpX = SwellNoise(worldXZ, 0.012, 0.022, 0.30, 0xc76e1943u);
    float3 warpZ = SwellNoise(worldXZ, 0.012, 0.022, 0.30, 0xa331c9e5u);
    float2 warp = warpLength * float2(warpX.x, warpZ.x);

    // ワールド単位のずれをメッシュの UV に換算する。
    float2 surfaceUV = meshUV + warp / axisSize;
    float2 uv = surfaceUV * TileScale;
    float4 displace = DisplaceMap.SampleLevel(LinearWrap, uv, 0);
    float4 normalFoam = NormalFoamMap.SampleLevel(LinearWrap, uv, 0);
    float heightGain = 1.0 + GetSwellHeightVariation() * heightNoise.x;
    float2 fftSlopeScale = SpectrumGridWidth * TileScale / axisSize;
    float3 normal = normalFoam.rgb * 2.0 - 1.0;
    float2 fftNormal = normal.xz * fftSlopeScale;

    if (SurfaceVariation > 0.0)
    {
        // 回転させた波を重ねて、単一の卓越方向に沿った波頭の並びを崩す。
        float2 local = (surfaceUV - 0.5) * axisSize;
        float2 crossed = local.x * crossAxisX + local.y * crossAxisZ;
        float2 crossedUV = (0.5 + crossed / axisSize) * TileScale + float2(0.413, 0.697);
        float4 crossDisplace = DisplaceMap.SampleLevel(LinearWrap, crossedUV, 0);
        float4 crossNormalFoam = NormalFoamMap.SampleLevel(LinearWrap, crossedUV, 0);
        float3 crossNormal = crossNormalFoam.rgb * 2.0 - 1.0;
        float2 crossFftNormal = crossNormal.xz * fftSlopeScale;
        float blend = 0.40 * SurfaceVariation;

        // サンプルした変位と法線の向きを、描画するメッシュの軸へ戻す。
        crossDisplace.xz = float2(dot(crossDisplace.xz, crossAxisX), dot(crossDisplace.xz, crossAxisZ));
        displace = lerp(displace, crossDisplace, blend);
        fftNormal = lerp(fftNormal, float2(dot(crossFftNormal, crossAxisX), dot(crossFftNormal, crossAxisZ)), blend);
        normal.y = lerp(normal.y, crossNormal.y, blend);
        normalFoam.a = lerp(normalFoam.a, crossNormalFoam.a, blend);
    }

    // 周期が一定のうねりを弱め、FFT 側の不規則な波頭を見せる。
    float swellAmplitude = LegacySwell.x * (1.0 - 0.70 * SurfaceVariation);
    float cycles = max(round(LegacySwell.y), 1.0);
    float2 wave1 = 6.28318530 * float2(cycles, round(cycles * 0.37));
    float2 wave2 = 6.28318530 * float2(-round(cycles * 0.52), max(round(cycles * 0.77), 1.0));
    float phase1 = dot(wave1, surfaceUV) - Time * LegacySwell.z;
    float phase2 = dot(wave2, surfaceUV) - Time * LegacySwell.z * 0.73;
    float sin1, cos1, sin2, cos2;
    sincos(phase1, sin1, cos1);
    sincos(phase2, sin2, cos2);
    float height = displace.y + swellAmplitude * (sin1 + 0.5 * sin2);

    // 局所波紋はタイリングや斜め方向の合成から外し、メッシュの元の UV で一度だけ重ねる。
    uint rippleWidth, rippleHeight;
    RippleMap.GetDimensions(rippleWidth, rippleHeight);
    float2 rippleTexel = 1.0 / float2(rippleWidth, rippleHeight);
    float2 rippleUV = meshUV + 0.5 * rippleTexel;
    float2 stepX = float2(rippleTexel.x, 0.0);
    float2 stepZ = float2(0.0, rippleTexel.y);
    float2 rippleState = RippleMap.SampleLevel(LinearClamp, rippleUV, 0);
    float ripple = rippleState.x;
    float left = RippleMap.SampleLevel(LinearClamp, rippleUV - stepX, 0).x;
    float right = RippleMap.SampleLevel(LinearClamp, rippleUV + stepX, 0).x;
    float down = RippleMap.SampleLevel(LinearClamp, rippleUV - stepZ, 0).x;
    float up = RippleMap.SampleLevel(LinearClamp, rippleUV + stepZ, 0).x;
    float2 rippleSlope = float2(right - left, up - down) / (2.0 * rippleTexel * axisSize);
    float rippleCell = SpectrumGridWidth * rippleTexel.x;
    float rippleCurvature = abs(left + right + down + up - 4.0 * ripple) / max(rippleCell * rippleCell, 1e-6);
    float rippleFoam = saturate((rippleCurvature - RippleFoamThreshold) * RippleFoamStrength);

    // FFT の変位と波紋の高さを頂点のワールド座標に加える。
    float3 orbitalOffset = displace.x * axisX + displace.z * axisZ;
    output.offset = orbitalOffset + (height * heightGain + ripple) * axisY;
    output.orbitalOffset = orbitalOffset.xz;

    float2 swellSlope = swellAmplitude * (wave1 * cos1 + 0.5 * wave2 * cos2) / axisSize;
    float2 baseNormal = fftNormal - normal.y * swellSlope;

    // サンプル位置の歪みと波高倍率の勾配で法線を補正し、反射を変位後の波頭に合わせる。
    float2 warpNormal = warpLength * (warpX.yz * baseNormal.x + warpZ.yz * baseNormal.y);
    float2 heightNormal = heightGain * warpNormal - (normal.y * height * GetSwellHeightVariation()) * heightNoise.yz;
    float2 horizontalNormal = heightGain * baseNormal + float2(dot(heightNormal, axisX.xz), dot(heightNormal, axisZ.xz))
                            - normal.y * rippleSlope;
    output.normal = normalize(horizontalNormal.x * axisX + normal.y * axisY + horizontalNormal.y * axisZ);

    // 変位と同じ UV の泡を使い、波高倍率で強弱を付ける。
    float steepness = length(fftNormal) / max(abs(normal.y), 0.05);
    float whitecap = 0.65 * smoothstep(0.06, 0.45, displace.y * heightGain) * smoothstep(0.02, 0.12, steepness);
    output.foam = max(max(saturate(normalFoam.a * heightGain), whitecap), rippleFoam);

    output.detailVariation = float4(7.0 * float2(warpX.x, warpZ.x) + heightNoise.x * float2(2.5, -3.0),
                                    0.65 * heightNoise.x, SurfaceVariation);
    output.rippleFoam = rippleFoam;
    // 波紋の前後の高さと傾きから、波紋が進む方向への泡の速度を近似する。
    float heightVelocity = (ripple - rippleState.y) * 60.0; // 波紋の固定更新は 1/60 秒。
    float2 motion = -heightVelocity * rippleSlope / (dot(rippleSlope, rippleSlope) + 0.02);
    motion *= min(1.0, 18.0 * rsqrt(max(dot(motion, motion), 1e-6)));
    output.rippleFlow = motion.x * axisX.xz + motion.y * axisZ.xz;
    return output;
}

#endif
