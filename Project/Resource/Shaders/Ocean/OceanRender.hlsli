cbuffer OceanRenderCB : register(b1)
{
    float3 SunDirection;        // 太陽方向（正規化済み、光源→シーン方向の逆）
    float SunPower;             // 太陽強度
    float3 SunColor;            // 太陽色
    float FresnelBias;          // Fresnel 最小反射率

    float3 OceanDeepColor;      // 深海の色（暗い青）
    float OceanRoughness;       // 海面の粗さ（スペキュラの広がり）

    float3 OceanShallowColor;   // 浅瀬・波頂点の色（青緑）
    float SSSStrength;          // SSS 強度

    float3 FoamColor;           // 泡の色（白）
    float FoamSoftness;         // 泡のエッジ柔らかさ

    float3 SkyColorHorizon;     // 地平線の空の色
    float UseEnvironmentMap;    // 0: sky gradient, 1: environment cubemap

    float3 SkyColorZenith;      // 天頂の空の色
    float OceanOpacity;         // 海面の基本不透明度
    float FoamTime;             // 泡ノイズのアニメーション時間
    float FoamScrollSpeed;      // 泡ノイズのスクロール速度
    float2 RenderPadding;
    float RefractionStrength;   // Environment cubemap refraction amount
    float LongWaveAmplitude;
    float LongWaveCycles;
    float LongWaveSpeed;
    float UseShallowWater;
    float ScreenRefraction;
    float WaterAbsorption;
    float CausticsStrength;
    float CausticsScale;
    float CausticsSpeed;
    float DetailNormalStrength;
    float ShallowWaterPadding;
    matrix InverseViewProjection;
    matrix WaterView;
    matrix ViewProjection;
    float3 UnderwaterColor;
    float UnderwaterVisibility;
    float3 WaterCameraPosition;
    float CameraWaterDepth;
    float GerstnerActive;
    float WaterSurfaceY;
    float NearPlaneWaterline;
    float UnderwaterPadding;
    // 泡の履歴テクスチャを、ワールド座標上の記録範囲に対応付ける。
    float2 FoamOrigin;
    float FoamRegionSize;
    float FoamHistoryEnabled;
}

/// ================================================================
/// 画面 UV と深度を逆ビュー射影行列でワールド座標に戻す
/// ================================================================
float3 ReconstructWorldPosition(float2 uv, float depth)
{
    float2 ndc = uv * float2(2.0, -2.0) + float2(-1.0, 1.0);
    float4 world = mul(float4(ndc, depth, 1.0), InverseViewProjection);
    return world.xyz / world.w;
}

/// ================================================================
/// ワールド座標と時間から水中に映る集光模様を計算する
/// ================================================================
float CausticsPattern(float2 worldXZ)
{
    float2 p = worldXZ * CausticsScale;
    float t = FoamTime * CausticsSpeed;

    // 時間と座標で集光模様の格子を歪ませる。
    float2 warp = sin(p.yx * float2(1.37, 1.81) + float2(t, -t * 0.73))
                + 0.45 * sin(p * 0.53 - t * 0.61);
    float2 bend = sin(float2(dot(p, float2(0.33, 0.19)), dot(p, float2(-0.22, 0.41)))
                    + t * float2(0.29, -0.37));
    float2 q = p + 0.72 * warp + 1.3 * bend;

    // ２方向に走る明線を組み合わせ、位置に応じて明るさを変える。
    float a = abs(sin(dot(q, float2(1.0, 0.57)) + t * 0.23));
    float b = abs(sin(dot(q, float2(-0.71, 1.18)) - t * 0.19));
    float edge = min(a, b);
    float breakup = 0.58 + 0.42 * sin(dot(p, float2(0.43, -0.69)) + t * 0.37);
    return (1.0 - smoothstep(0.02, 0.24, edge)) * breakup;
}
