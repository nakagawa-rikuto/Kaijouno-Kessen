#pragma once
/// ===include=== ///
#include "Engine/Graphics/Ocean/FFT/FFTOceanBase.h"
#include "Engine/Graphics/Ocean/FFT/FFTOceanCompute.h"
#include "Engine/DataInfo/OceanData.h"
#include "Math/Vector3.h"
#include "Math/Quaternion.h"
// c++
#include <memory>
#include <string>
#include <vector>
#include <d3d12.h>

namespace MiiEngine {
	/// ===前方宣言=== ///
	class CameraCommon;
	struct FFTOceanPreset;

	///=====================================================/// 
	/// FFTOceanGenerator
	///=====================================================///
	class FFTOceanGenerator {
	public:

		FFTOceanGenerator() = default;
		~FFTOceanGenerator();

		/// <summary>
		/// 初期化処理
		/// </summary>
		void Initialize(int gridSize);

		/// <summary>
		/// 更新処理
		/// </summary>
		void Update();

		/// <summary>
		/// 描画処理
		/// </summary>
		/// <param name="commandList">使用するコマンドリスト。</param>
		void Draw(BlendMode mode = BlendMode::KBlendModeNormal);

		/// <summary>
		/// ImGui表示処理
		/// </summary>
		void ShowImGui();

		/// <summary>
		/// 指定ワールド座標に波紋を発生させる。
		/// </summary>
		/// <param name="worldPos">波紋の中心ワールド座標（XZ 平面）</param>
		/// <param name="radius">波紋の初期半径（グリッドセル単位、推奨: 3〜10）</param>
		/// <param name="strength">波紋の強度（推奨: 0.5〜2.0）</param>
		void AddRipple(const Vector3& worldPos, float radius = 5.0f, float strength = 1.0f);

		// 発生点はワールド XZ。波長と振幅はワールド単位、速度は単位/秒、寿命は秒。
		void EmitWave(const Vector3& worldPos, float wavelength = 12.0f, float amplitude = 0.85f,
			float speed = 9.0f, float lifetime = 5.0f);
		void EmitDirectionalWave(const Vector3& worldPos, const DirectionalOceanWaveSettings& settings = {});

		/// 指定名のJSONプリセットを保存・読み込みします（Resource/Json/OceanPresets 配下）。
		bool SavePreset(const std::string& name);
		bool LoadPreset(const std::string& name);
		bool LoadPresetIfExists(const std::string& name);

	public: /// ===Getter=== ///

		// OceanParamsの取得
		OceanParams& GetOceanParams() const;
		// OceanRenderCBの取得
		OceanRenderCB& GetOceanRenderCB() const;
		std::optional<OceanSurfaceSample> SampleSurface(const Vector2& worldXZ) const;

	public: /// ===Setter=== ///

		// カメラの設定
		void SetCamera(CameraCommon* camera);
		// 座標の設定
		void SetTranslate(const Vector3& translate);
		// 回転の設定
		void SetRotate(const Quaternion& rotate);
		// スケールの設定
		void SetScale(const Vector3& scale);
		// OceanRenderCBの設定
		void SetOceanRenderCB(const OceanRenderCB& data);
		// OceanParamsの設定（CS側）
		void SetOceanParams(const OceanParams& params);
		// タイルスケールの設定
		void SetTileScale(float tileScale);
		// サイズの設定
		void SetSize(float size);
		void SetGerstnerEnabled(bool enabled);

	private:

		// グリッドサイズ
		int gridSize_ = 256;
		bool useGerstner_ = false;
		float surfaceVariation_ = 0.65f;
		bool useFoamHistory_ = true;
		float foamHalfLife_ = 2.5f;
		float foamDeltaTime_ = 0.0f;
		std::vector<OceanWaveEvent> waveEvents_;
		int manualWaveType_ = 0;
		Vector2 directionalWaveCenter_{-10.0f, -5.0f};
		DirectionalOceanWaveSettings directionalWaveTest_;
		Vector2 waveTestCenter_{0.0f, -5.0f};
		float waveTestWavelength_ = 12.0f;
		float waveTestAmplitude_ = 0.85f;
		float waveTestSpeed_ = 9.0f;
		float waveTestLifetime_ = 5.0f;
		GerstnerWaveSettings gerstnerWaves_[3]{
			{72.0f, 0.68f, 38.0f, 6.4f, 0.26f},
			{38.0f, 0.24f, 17.0f, 4.7f, 0.18f},
			{114.0f, 0.13f, 10.0f, 3.8f, 0.12f},
		};

		/// ===バッファリソース=== ///
		std::unique_ptr<BufferBase> vertex_; // 頂点バッファ
		std::unique_ptr<BufferBase> index_;  // インデックスバッファ

		/// ===データポインタ=== ///
		OceanGridVertex* vertexData_ = nullptr;
		uint32_t* indexData_ = nullptr;

		/// ===バッファービュー=== ///
		D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
		D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

		// Count
		uint32_t vertexCount_ = 0;
		uint32_t indexCount_ = 0;

		/// ===コンポーネント=== ///
		std::unique_ptr<FFTOceanBase> base_;       // VS/PS用バッファ管理
		std::unique_ptr<FFTOceanCompute> compute_; // CS用バッファ・ディスパッチ管理

		/// ===Transform=== ///
		QuaternionTransform transform_;

		/// ===波紋=== ///
		std::vector<RippleInjection> ripplenInjections_;
		Vector2 ripplePos_;
		// ImGui用の波紋テストパラメータ
		float rippleTestRadius_ = 5.0f;
		float rippleTestStrength_ = 1.0f;

		/// ===保存用=== ///
		char presetName_[64] = "OceanPreset";
		std::string presetStatus_;

	private:

		/// <summary>
		/// 頂点バッファの生成（XZ 平面グリッド）
		/// </summary>
		void CreateVertexBuffer(ID3D12Device* device);

		/// <summary>
		/// インデックスバッファの生成
		/// </summary>
		void CreateIndexBuffer(ID3D12Device* device);

		/// <summary>
		/// ワールド行列の更新
		/// </summary>
		void UpdateWorldMatrix();

		/// <summary>
		/// Ripplenインジェクションをフラッシュします。
		/// </summary>
		/// <param name="commandList">グラフィックスコマンドを記録するためのD3D12コマンドリスト。</param>
		void FlushRipplenInjections(ID3D12GraphicsCommandList* commandList);
		void AddWaveEvent(OceanWaveEvent event);
		float MinimumWaveSize() const;

		FFTOceanPreset CapturePreset() const;
		void ApplyPreset(const FFTOceanPreset& preset);
	};
}
