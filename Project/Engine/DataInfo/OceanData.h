#pragma once
///===Include===///
// C++ 標準ライブラリ
#include <cstdint>
// 数学
#include "Math/Vector2.h"
#include "Math/Vector3.h"
#include "Math/Vector4.h"
#include "Math/Matrix4x4.h"

namespace MiiEngine {
    ///=====================================================///
    /// Ocean Shader用データ構造
    ///=====================================================///

    const int kWaveCount_ = 3; // 使用する波の数

    /// <summary>
    /// 波情報構造体（ゲルストナー波用）
    /// </summary>
    struct OceanShaderInfo {
        Vector3 distance;   // 波の方向ベクトル
        float amplitude;    // 波の振幅
        float length;       // 波の波長
        float speed;        // 波の速度
        float time;         // 時間
        float padding;      // アライメント用（16バイト境界）
    };

    /// <summary>
    /// 波紋情報構造体
    /// </summary>
    struct RippleInfo {
        Vector2 position;   // 波紋の中心位置(XZ平面)
        float startTime;    // 波紋の開始時間
        float intensity;    // 波紋の強度
        float duration;     // 波紋の持続時間
        float maxRadius;    // 波紋の最大半径
        float speed;        // 波紋の拡散速度
        float padding;      // アライメント用
    };

    /// <summary>
    /// 波紋データ（CPU側管理用）
    /// </summary>
    struct RippleData {
        Vector2 position;
        float startTime;
        float intensity;
        float duration;
        float maxRadius;
        float speed;
        int priority;       // 優先度（新しいほど高い）
        bool isActive;
    };

    /// <summary>
    /// 波紋バッファ（GPU送信用）
    /// </summary>
    struct RippleBufferForGPU {
        RippleInfo ripples[8];  // 最大8つの波紋
        int activeCount;        // アクティブな波紋の数
        float currentTime;      // 現在時刻
        float rippleSpeed;      // デフォルトの拡散速度
        float rippleDecay;      // デフォルトの減衰率
    };

    /// <summary>
    /// 海の色情報
    /// </summary>
    struct OceanColorInfo {
        Vector3 seaBase;        // 基本の海の色
        float padding1;
        Vector3 seaShallow;     // 浅瀬の色
        float padding2;
        Vector3 sky;            // 空の色
        float padding3;
        Vector3 deepWater;      // 深海の色
        float baseStrength;     // 色の強度
        float heightOffset;     // 波の高さに基づいた色のオフセット
        float waterClarity;     // 水の透明度
        float foamThreshold;    // 泡の閾値
    };

    /// <summary>
    /// Compute Shader出力用頂点データ
    /// </summary>
    struct WaveVertexData {
        Vector3 position;   // 波の影響を受けた位置
        Vector3 normal;     // 計算された法線
        Vector2 worldXZ;    // ワールド座標のXZ
        float padding;      // アライメント用
    };
}


namespace MiiEngine {
    ///=====================================================///
	/// CS用の定数バッファ構造体
    ///=====================================================///
    
    ///-------------------------------------------///
    /// OceanParams
    ///-------------------------------------------///
    struct OceanParams {
		uint32_t gridSize;       // グリッドのサイズ
		float gridWidth;         // グリッドの幅
		float time;              // 経過時間
		float windowSpeed;       // ウィンドウの速度
		Vector2 windDirection;   // 風の方向
		float amplitude;         // 波の振幅
		float lambda;            // 波長
		float foamThreshold;     // 泡の閾値
        float rippleFoamStrength;  // 波紋由来の泡の強さ
        float rippleFoamThreshold; // 波紋由来の泡の曲率しきい値
        float padding;
    };

    ///=====================================================///
    /// PS用定数バッファ構造体
    ///=====================================================///
    
    struct OceanRenderCB {
        Vector3 sunDirection;    // 太陽の方向
        float sunPower;          // 太陽の強度
        Vector3 sunColor;        // 太陽の色
        float fresnelBias;       // Fresnelの最小反射率
        Vector3 deepColor;       // 深海の色
        float roughness;         // 海面の粗さ
        Vector3 shallowColor;    // 浅瀬・波頂点の色
        float sssStrength;       // SSS強度
        Vector3 foamColor;       // 泡の色
        float foamSoftness;      // 泡のエッジの柔らかさ
        Vector3 skyColorHorizon; // 地平線の空の色
        float useEnvironmentMap; // 0: sky gradient, 1: environment cubemap
        Vector3 skyColorZenith;  // 天頂の空の色
        float OceanOpacity;      // 海面の基本不透明度
        float foamTime;          // 泡ノイズのアニメーション時間
        float foamScrollSpeed;   // 泡ノイズのスクロール速度
        float renderPadding[2];  // 16バイト境界用
        float refractionStrength; // 環境マップ屈折の強さ
        float longWaveAmplitude; // 広域波の高さ
        float longWaveCycles;    // タイル内の広域波の周期数
        float longWaveSpeed;     // 広域波の進行速度
        float useShallowWater = 0.0f;
        float screenRefraction = 0.015f;
        float waterAbsorption = 0.18f;
        float causticsStrength = 0.35f;
        float causticsScale = 0.65f;
        float causticsSpeed = 0.65f;
        float detailNormalStrength = 0.08f;
        float shallowWaterPadding = 0.0f;
        Matrix4x4 inverseViewProjection{};
        Matrix4x4 waterView{};
        Matrix4x4 viewProjection{};
        Vector3 underwaterColor{0.025f, 0.21f, 0.25f};
        float underwaterVisibility = 18.0f; // 距離単位。透過率が約 5% になる距離
        Vector3 waterCameraPosition{};
        float cameraWaterDepth = 0.0f;
        float gerstnerActive = 0.0f;
        float waterSurfaceY = 0.0f;
        float nearPlaneWaterline = 0.0f;
        float underwaterPadding = 0.0f;
        Vector2 foamOrigin{};
        float foamRegionSize = 0.0f;
        float foamHistoryEnabled = 0.0f;
    };

    ///=====================================================///
    /// VS用定数バッファ構造体
    ///=====================================================///
    
    inline constexpr uint32_t kMaxOceanWaveEvents = 24;

    struct DirectionalOceanWaveSettings {
        float directionDegrees = 0.0f; // 0° は +X、90° は +Z
        float width = 32.0f;            // 進行方向に直交する波の全幅
        float length = 14.0f;           // 進行方向に沿った波の全長
        float amplitude = 1.35f;
        float speed = 9.0f;             // ワールド単位/秒
        float lifetime = 5.0f;          // 秒
    };

    struct OceanWaveEvent {
        Vector2 center;
        float length;    // 円形波の波長、または直進波の前後の長さ
        float amplitude;
        float speed;
        float lifetime;
        float age;
        Vector2 direction{};
        float width = 0.0f;
    };

    struct OceanSurfaceSample {
        float height;
        Vector2 horizontalVelocity; // ワールド XZ、単位/秒
    };

    struct TransformCB {
        Matrix4x4 world;
        Matrix4x4 view;
        Matrix4x4 projection;
        Vector3 cameraPos;
        float size;
        float tileScale;
        float longWaveAmplitude;
        float longWaveCycles;
        float longWaveSpeed;
        float time;
        float spectrumGridWidth;
        float surfaceVariation = 0.0f;
        float cbPad = 0.0f;
        Vector4 gerstnerWaves[3]{}; // direction XZ, amplitude, wavenumber
        float gerstnerPhases[4]{}; // phase offset at the current time
        float gerstnerHorizontal[4]{}; // horizontal amplitude
        uint32_t waveEventCount = 0;
        float waveEventPadding[3]{};
        Vector4 waveEvents[kMaxOceanWaveEvents]{}; // center XZ, travel distance, amplitude
        Vector4 waveEventShape[kMaxOceanWaveEvents]{}; // inverse half-width, wavenumber, propagation speed
        Vector4 waveEventFootprint[kMaxOceanWaveEvents]{}; // direction XZ, inverse lateral half-width (0 for radial waves)
        float gerstnerPhaseSpeeds[4]{}; // angular frequencies in radians per second
        float rippleFoamStrength = 0.0f;
        float rippleFoamThreshold = 0.0f;
        Vector2 fftFoamDrift{};
    };

    struct GerstnerWaveSettings {
        float directionDegrees;
        float amplitude;
        float wavelength;
        float speed; // world units per second
        float steepness; // maximum horizontal slope contribution
    };

    ///-------------------------------------------///
    /// OceanGridVertex
    ///-------------------------------------------///
    struct OceanGridVertex {
        Vector3 position; // POSITION (x, 0, z)
        Vector2 texCoord; // TEXCOORD0
    };

    ///-------------------------------------------///
	/// RippleVertex
    ///-------------------------------------------///
    struct RippleParams {
		uint32_t gridSize; // グリッドのサイズ
        float cellSize;    // セルサイズ
        float waveSpeed;   // 速度
        float deltaTime;   // デルタタイム
        float damping;     // 減衰率
		uint32_t pingPong; // ピンポンバッファの切り替えフラグ
		float padding[2];
    };

    ///-------------------------------------------///
    /// RippleInjection
    ///-------------------------------------------///
    struct RippleInjection {
        Vector2 uv;     // 位置
        float radius;   // 半径
        float strength; // 強さ
    };

    ///-------------------------------------------///
    /// RippleInjectionArray
    ///-------------------------------------------///
    struct RippleInjectionArray {
        uint32_t count;
        float padding[3];
        RippleInjection injections[32];
    };
}
