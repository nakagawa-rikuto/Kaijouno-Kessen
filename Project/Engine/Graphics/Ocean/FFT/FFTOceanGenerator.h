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
		/// <summary>
		/// 海面生成処理の初期化前の状態を作る。
		/// </summary>
		FFTOceanGenerator() = default;

		/// <summary>
		/// 頂点・インデックスバッファのマップを解除してリソースを解放する。
		/// </summary>
		~FFTOceanGenerator();

		/// <summary>
		/// 海面の描画と計算を初期化し、格子メッシュを作る。
		/// </summary>
		void Initialize(int gridSize);

		/// <summary>
		/// 海面の行列、波の時刻、波のイベントをフレームごとに更新する。
		/// </summary>
		void Update();

		/// <summary>
		/// 選択した波の方式で海面を描き、必要に応じて水中の画面効果を重ねる。
		/// </summary>
		/// <param name="commandList">使用するコマンドリスト。</param>
		void Draw(BlendMode mode = BlendMode::KBlendModeNormal);

		/// <summary>
		/// 波・描画・プリセットのデバッグ設定を表示する。
		/// </summary>
		void ShowImGui();

		/// <summary>
		/// 指定した位置に波紋を予約し、Gerstner 描画時は波のイベントに変換する。
		/// </summary>
		/// <param name="worldPos">波紋の中心ワールド座標（XZ 平面）</param>
		/// <param name="radius">波紋の初期半径（グリッドセル単位、推奨: 3〜10）</param>
		/// <param name="strength">波紋の強度（推奨: 0.5〜2.0）</param>
		void AddRipple(const Vector3& worldPos, float radius = 5.0f, float strength = 1.0f);

		/// <summary>
		/// 指定した位置から広がる円形の波を登録する。
		/// </summary>
		void EmitWave(const Vector3& worldPos, float wavelength = 12.0f, float amplitude = 0.85f,
			float speed = 9.0f, float lifetime = 5.0f);

		/// <summary>
		/// 指定した方向と幅を持つ波を登録する。
		/// </summary>
		void EmitDirectionalWave(const Vector3& worldPos, const DirectionalOceanWaveSettings& settings = {});

		/// <summary>
		/// 現在の海面設定を指定名の JSON プリセットに保存する。
		/// </summary>
		bool SavePreset(const std::string& name);

		/// <summary>
		/// 指定名の JSON プリセットを読み込み、海面に適用する。
		/// </summary>
		bool LoadPreset(const std::string& name);

		/// <summary>
		/// 指定名のプリセットがある場合に読み込んで適用する。
		/// </summary>
		bool LoadPresetIfExists(const std::string& name);

	public: /// ===Getter=== ///
		/// <summary>
		/// FFT 計算パラメータへの参照を返す。
		/// </summary>
		OceanParams& GetOceanParams() const;

		/// <summary>
		/// 海面の描画パラメータへの参照を返す。
		/// </summary>
		OceanRenderCB& GetOceanRenderCB() const;

		/// <summary>
		/// 指定のワールド座標で海面の高さと水平流速を取得する。
		/// </summary>
		std::optional<OceanSurfaceSample> SampleSurface(const Vector2& worldXZ) const;

	public: /// ===Setter=== ///
		/// <summary>
		/// 海面描画に使うカメラを設定する。
		/// </summary>
		void SetCamera(CameraCommon* camera);

		/// <summary>
		/// 海面メッシュの移動量を設定する。
		/// </summary>
		void SetTranslate(const Vector3& translate);

		/// <summary>
		/// 海面メッシュの回転を設定する。
		/// </summary>
		void SetRotate(const Quaternion& rotate);

		/// <summary>
		/// 海面メッシュの拡大率を設定する。
		/// </summary>
		void SetScale(const Vector3& scale);

		/// <summary>
		/// 海面の描画パラメータを設定する。
		/// </summary>
		void SetOceanRenderCB(const OceanRenderCB& data);

		/// <summary>
		/// FFT 計算パラメータを設定する。
		/// </summary>
		void SetOceanParams(const OceanParams& params);

		/// <summary>
		/// テクスチャのタイリング倍率を設定する。
		/// </summary>
		void SetTileScale(float tileScale);

		/// <summary>
		/// 海面のサイズとメッシュの拡大率を設定する。
		/// </summary>
		void SetSize(float size);

		/// <summary>
		/// Gerstner 波と FFT の描画方式を切り替える。
		/// </summary>
		void SetGerstnerEnabled(bool enabled);

	private:

		// グリッドサイズ
		int gridSize_ = 256;
		bool useGerstner_ = false;
		float surfaceVariation_ = 0.90f;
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
		/// XZ 平面上の格子の頂点を作り、頂点バッファに格納する。
		/// </summary>
		void CreateVertexBuffer(ID3D12Device* device);

		/// <summary>
		/// 格子の各マスを２つの三角形に分け、インデックスを格納する。
		/// </summary>
		void CreateIndexBuffer(ID3D12Device* device);

		/// <summary>
		/// 拡大・回転・移動を合成して海面のワールド行列を更新する。
		/// </summary>
		void UpdateWorldMatrix();

		/// <summary>
		/// 予約した波紋を GPU に送信してキューを空にする。
		/// </summary>
		/// <param name="commandList">グラフィックスコマンドを記録するためのD3D12コマンドリスト。</param>
		void FlushRipplenInjections(ID3D12GraphicsCommandList* commandList);

		/// <summary>
		/// 波のイベントを検証し、上限に達した場合は既存の波と入れ替える。
		/// </summary>
		void AddWaveEvent(OceanWaveEvent event);

		/// <summary>
		/// メッシュ上で表示できる波の最小寸法を求める。
		/// </summary>
		float MinimumWaveSize() const;

		/// <summary>
		/// 現在の海面設定から保存対象の値を取り出す。
		/// </summary>
		FFTOceanPreset CapturePreset() const;

		/// <summary>
		/// プリセットの波・描画・メッシュ・波紋の設定を適用する。
		/// </summary>
		void ApplyPreset(const FFTOceanPreset& preset);
	};
}
