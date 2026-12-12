#pragma once
///===Include===///
/// ===include=== ///
#include "Engine/Graphics/Base/BufferBase.h"
#include "Engine/DataInfo/OceanData.h"
#include "Math/Matrix4x4.h"
// c++
#include <memory>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <vector>
#include <d3d12.h>

namespace MiiEngine {
	/// ===前方宣言=== ///
	class CameraCommon;
	class SRVManager;

	///=====================================================///
	/// FFTOceanBase
	///=====================================================///
	class FFTOceanBase {
	public:
		/// <summary>
		/// 描画リソースの初期化前の状態を作る。
		/// </summary>
		FFTOceanBase() = default;

		/// <summary>
		/// 定数バッファのマップを解除し、シーンと泡のディスクリプタを解放する。
		/// </summary>
		~FFTOceanBase();

		/// <summary>
		/// 泡の履歴、シーンのコピー、海面描画用の定数バッファを作る。
		/// </summary>
		/// <param name="device">初期化に使用するD3D12デバイスへのポインタ。</param>
		void Initialize(ID3D12Device* device);

		/// <summary>
		/// カメラ行列と水面判定を更新し、描画用の定数バッファに反映する。
		/// </summary>
		void Update(const OceanParams& params);

		/// <summary>
		/// カメラ周辺の泡の履歴を更新し、描画用の参照先を切り替える。
		/// </summary>
		void UpdateFoam(ID3D12GraphicsCommandList* commandList, float deltaTime, float halfLife);

		/// <summary>
		/// 泡の履歴を無効化し、次回の更新で履歴を作り直す。
		/// </summary>
		void ResetFoam();

		/// <summary>
		/// Gerstner 波と波のイベントを CPU とシェーダーで使う形式に変換する。
		/// </summary>
		void UpdateSurface(const GerstnerWaveSettings* waves, std::span<const OceanWaveEvent> events, float variation);

		/// <summary>
		/// 指定のワールド座標で海面の高さと水平流速を求める。
		/// </summary>
		std::optional<OceanSurfaceSample> SampleSurface(const Vector2& worldXZ) const;

		// 物体の周辺だけ GPU で波面を調べ、次の更新で浮力に使う。
		void DispatchFFTSurfaceSamples(ID3D12GraphicsCommandList* commandList);

		/// <summary>
		/// 前フレームの波高を受け取り、水平変位の時間差分と波紋から流速を求める
		/// </summary>
		void ReadFFTSurfaceSamples();

		/// <summary>
		/// FFT 海面の取得要求とサンプル結果を初期化する。
		/// </summary>
		void ResetFFTSurfaceSamples();

		/// <summary>
		/// 海面描画に使う定数バッファとテクスチャをバインドする。
		/// </summary>
		/// <param name="commandList">バインド先のDirect3D 12グラフィックスコマンドリスト。</param>
		void Bind(ID3D12GraphicsCommandList* commandList);

		/// <summary>
		/// 海面を描画する前後のシーン色と深度を用途に応じてコピーする。
		/// </summary>
		void CaptureScene(ID3D12GraphicsCommandList* commandList, bool afterWater = false);

	public: ///===Setter===///
		// 海面の描画と水面判定に使うカメラを設定する。
		void SetCamera(CameraCommon* camera);
		// 海面の描画パラメータを設定する。
		void SetOceanRenderCB(const OceanRenderCB& data);
		// 海面のワールド行列を設定する。
		void SetWorldMatrix(const Matrix4x4& world);
		// テクスチャのタイリング倍率を設定する。
		void SetTileScale(float tileScale);
		// 海面のサイズを設定する。
		void SetSize(float size);
		// 変位マップの SRV インデックスを設定する。
		void SetDisplaceSRVIndex(uint32_t index);
		// 法線と泡のマップの SRV インデックスを設定する。
		void SetNormalFoamSRVIndex(uint32_t index);
		// 波紋テクスチャの SRV インデックスを設定する。
		void SetRippleSRVIndex(uint32_t index);
		// 反射と屈折に使う環境マップの名前を設定する。
		void SetEnvironmentMapName(const std::string& name);

	public: ///===Getter===///
		// 海面の描画パラメータへの参照を返す。
		OceanRenderCB& GetOceanRenderCB();
		// テクスチャのタイリング倍率を返す。
		float GetTileScale() const;
		// 海面のサイズを返す。
		float GetSize() const;

	protected: ///===メンバ変数===///
		// SRVマネージャーへのポインタ
		SRVManager* srvManager_ = nullptr;

		/// ===バッファリソース=== ///
		// TransformCB(b0)VS
		std::unique_ptr<BufferBase> transformBuffer_;
		TransformCB* transformCBData_ = nullptr;
		// OceanRenderCB(b1)PS
		std::unique_ptr<BufferBase> oceanBuffer_;
		OceanRenderCB* oceanRenderCBData_ = nullptr;
		// 海面描画用のテクスチャ（t0〜t4）
		uint32_t srvDisplaceIndex_ = 0;	  // t0
		uint32_t srvNormalFoamIndex_ = 0; // t1
		uint32_t srvRippleIndex_ = 0;      // t2
		std::string environmentMapName_; // t4
		ComPtr<ID3D12Resource> sceneColorCopy_;
		ComPtr<ID3D12Resource> sceneDepthCopy_;
		ComPtr<ID3D12Resource> sceneWithWaterDepthCopy_;
		uint32_t sceneSrvIndex_ = 0;

		/// ===カメラ=== ///
		CameraCommon* camera_ = nullptr;

		/// ===Transform=== ///
		Matrix4x4 worldMatrix_{};
		float tileScale_ = 1.0f;
		float size_ = 1.0f;

		/// ===OceanRenderCBデフォルト値=== ///
		OceanRenderCB oceanRenderCB_ = {
			{ 0.0f, -1.0f, 0.0f },    // sunDirection
			30.0f,                    // sunPower
			{ 1.0f, 0.95f, 0.8f },    // sunColor
			0.02f,                    // fresnelBias
			{ 0.0f, 0.05f, 0.1f },    // deepColor
			0.1f,                     // roughness
			{ 0.0f, 0.5f, 0.5f },     // shallowColor
			0.5f,                     // sssStrength
			{ 1.0f, 1.0f, 1.0f },     // foamColor
			0.5f,                     // foamSoftness
			{ 0.6f, 0.7f, 0.9f },     // skyColorHorizon
			0.0f,                     // useEnvironmentMap
			{ 0.1f, 0.2f, 0.5f },     // skyColorZenith
			1.0f,                     // OceanOpacity
			0.0f,                     // foamTime
			1.0f,                     // foamScrollSpeed
			{ 0.0f, 0.0f },            // renderPadding
			0.35f,                    // refractionStrength
			0.12f,                    // longWaveAmplitude
			2.0f,                     // longWaveCycles
			0.25f                     // longWaveSpeed
		};

	private: ///===メンバ変数===///
		using SurfaceCell = std::pair<int32_t, int32_t>;
		struct FFTCellSample {
			OceanSurfaceSample surface;
			Vector2 orbitalOffset;
		};

	private: ///===メンバ関数===///
		/// <summary>
		/// FFT の近傍サンプルから船体などが接する位置の高さと流速を補間する
		/// </summary>
		OceanSurfaceSample SampleFFTSurface(const Vector2& worldXZ, float meanHeight) const;
		/// <summary>
		/// 問い合わせ座標・GPU の出力・CPU の読み戻し用にバッファを確保する
		/// </summary>
		void ResizeFFTSampleBuffers(size_t count);

	private: ///===メンバ変数===///
		mutable std::set<SurfaceCell> requestedSurfaceCells_;
		std::vector<SurfaceCell> submittedSurfaceCells_;
		std::map<SurfaceCell, FFTCellSample> fftSurfaceCells_;
		ComPtr<ID3D12Resource> fftSamplePositions_;
		ComPtr<ID3D12Resource> fftSampleResults_;
		ComPtr<ID3D12Resource> fftSampleReadback_;
		size_t fftSampleCapacity_ = 0;
		float fftSurfaceCellSize_ = 2.0f;
		float fftSubmittedTime_ = 0.0f;
		float fftSampleTime_ = 0.0f;
		bool discardFFTSamples_ = false;

		// 履歴テクスチャの解像度と、記録するワールド XZ 領域の一辺。
		static constexpr uint32_t kFoamResolution_ = 384;
		static constexpr uint32_t kFoamThreads_ = 8;
		static constexpr float kFoamRegionSize_ = 384.0f;
		static constexpr auto kFoamReadState_ = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;

		// シェーダーと共通の波高・位相ノイズ定数
		static constexpr float kSwellHeightVariation_ = 0.85f;
		static constexpr float kSwellWarpLength_ = 14.0f;
		static constexpr float kSwellMaxPhaseOffset_ = 2.6f;
		// 2 層の位相ノイズの合成勾配の上限。各軸の補間勾配は最大で周波数の 3 倍。
		static constexpr float kSwellBendSlopeBound_ = 0.146f;

	private: ///===メンバ関数===///
		/// <summary>
		/// 海面の描画パラメータをマップ済みの定数バッファに書き込む。
		/// </summary>
		void WriteOceanRenderCB();

		/// <summary>
		/// 頂点変換と波の定数を更新し、定数バッファに書き込む。
		/// </summary>
		void WriteTransformCB(const OceanParams& params);

		/// <summary>
		/// カメラの水深とニアクリップ面が波面に触れる可能性を判定する。
		/// </summary>
		void UpdateWaterline();

	private: ///===メンバ変数===///
		TransformCB transformFrame_{};
		float waveHeightBound_ = 0.0f;
		float lateralDisplacement_ = 0.0f;
		ComPtr<ID3D12Resource> foamTextures_[2];
		uint32_t foamDescriptorBase_ = 0; // SRV 2枚、続けて同じ2枚のUAV
		uint32_t foamReadIndex_ = 0;
		bool foamHistoryValid_ = false;
		Vector2 foamHistoryOrigin_{};

	private: ///===メンバ関数===///
		/// <summary>
		/// 泡の履歴を交互に読み書きするテクスチャとビューを作る。
		/// </summary>
		void InitializeFoam(ID3D12Device* device);
	};
}
