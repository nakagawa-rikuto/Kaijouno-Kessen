#pragma once
/// ===include=== ///
#include "Engine/Graphics/Base/BufferBase.h"
#include "Engine/Graphics/Base/UAV.h"
#include "Engine/Graphics/Pipeline/CS/CSPSOCommon.h"
#include "Engine/DataInfo/OceanData.h"
#include "Engine/Graphics/Ocean/Ripples/RippleSimulator.h"
// c++
#include <memory>
#include <d3d12.h>
#include <wrl.h>

namespace MiiEngine {
	/// ===前方宣言=== ///
	class SRVManager;

	///=====================================================///
	/// FFTOceanCompute
	///=====================================================///
	class FFTOceanCompute {
	public:
		/// <summary>
		/// FFT 計算リソースの初期化前の状態を作る。
		/// </summary>
		FFTOceanCompute() = default;

		/// <summary>
		/// 波紋シミュレーターと FFT 計算用のリソースを解放する。
		/// </summary>
		~FFTOceanCompute();

		/// <summary>
		/// FFT 計算用のバッファとテクスチャを作り、波紋シミュレーターを初期化する。
		/// </summary>
		/// <param name="device">使用するID3D12Deviceへのポインタ。</param>
		/// <param name="gridSize">グリッドサイズ。</param>
		void Initialize(ID3D12Device* device, int gridSize);

		/// <summary>
		/// 計算時刻と波紋を更新し、波の設定変更に応じてスペクトルの再生成を予約する。
		/// </summary>
		/// <param name="deltaTime">前フレームからの経過時間。</param>
		void Update(float deltaTime);

		/// <summary>
		/// 波のスペクトルを逆 FFT にかけ、描画用の変位・法線・泡を生成する。
		/// </summary>
		/// <param name="commandList">使用するコマンドリスト。</param>
		void Dispatch(ID3D12GraphicsCommandList* commandList);

		/// <summary>
		/// 変位と法線・泡のマップを次回の計算で書き込める状態に戻す。
		/// </summary>
		/// <param name="commandList">リソース状態の遷移を記録するために使用されるDirect3D 12グラフィックスコマンドリスト。</param>
		void ResetResourceStatesForNextFrame(ID3D12GraphicsCommandList* commandList);

	public: /// ===Getter=== ///
		/// <summary>
		/// 海面の変位マップを返す。
		/// </summary>
		ID3D12Resource* GetDisplacementMap() const;

		/// <summary>
		/// 法線と泡を格納したマップを返す。
		/// </summary>
		ID3D12Resource* GetNormalFoamMap() const;

		/// <summary>
		/// FFT 計算パラメータへの参照を返す。
		/// </summary>
		OceanParams& GetOceanParams();

		/// <summary>
		/// 変位マップの SRV インデックスを返す。
		/// </summary>
		uint32_t GetSRVDisplaceIndex() const;

		/// <summary>
		/// 法線と泡のマップの SRV インデックスを返す。
		/// </summary>
		uint32_t GetSRVNormalFoamIndex() const;

		/// <summary>
		/// 波紋シミュレーターを返す。
		/// </summary>
		RippleSimulator* GetRippleSimulator() const;

	public: /// ===Setter=== ///
		/// <summary>
		/// FFT 計算パラメータを設定し、グリッド幅を波紋側と同期する。
		/// </summary>
		void SetOceanParams(const OceanParams& params);

		/// <summary>
		/// FFT 計算パラメータのグリッドサイズを設定する。
		/// </summary>
		void SetGridSize(uint32_t gridSize);

	private:

		/// ===定数=== ///
		static constexpr uint32_t kDefaultGridSize_ = 256;
		static constexpr uint32_t kThreadGroupSize_ = 16;

		/// ===経過時間=== ///
		float elapsedTime_ = 0.0f;
		bool isInitialized_ = false;

		/// ===SRVManager=== ///
		SRVManager* srvManager_ = nullptr;

		/// ===OceanParams定数バッファ=== ///
		std::unique_ptr<BufferBase> oceanParamsBuffer_;
		OceanParams* oceanParamsData_ = nullptr;

		/// ===UAVテクスチャリソース（u0〜u7）=== ///
		//  u0: H0Texture      初期スペクトル
		std::unique_ptr<BufferBase> h0Resource_;
		UAV h0UAV_;
		//  u1: HktTexture     時間更新スペクトル（高さ）
		std::unique_ptr<BufferBase> hktResource_;
		UAV hktUAV_;
		//  u2: DxTexture      水平変位スペクトル X
		std::unique_ptr<BufferBase> dxResource_;
		UAV dxUAV_;
		//  u3: DzTexture      水平変位スペクトル Z
		std::unique_ptr<BufferBase> dzResource_;
		UAV dzUAV_;
		//  u4: PingTexture    IFFT Ping バッファ
		std::unique_ptr<BufferBase> pingResource_;
		UAV pingUAV_;
		//  u5: PongTexture    IFFT Pong バッファ
		std::unique_ptr<BufferBase> pongResource_;
		UAV pongUAV_;
		//  u6: DisplaceMap    最終変位マップ
		std::unique_ptr<BufferBase> displaceResource_;
		UAV displaceUAV_;
		//  u7: NormalFoamMap  法線 + 泡強度
		std::unique_ptr<BufferBase> normalFoamResource_;
		UAV normalFoamUAV_;

		// UAVインデックスを管理
		uint32_t uavIndices_[8] = {};

		// SRVインデックスを管理
		uint32_t srvHeightIndex_ = 0;
		uint32_t srvDxIndex_ = 0;
		uint32_t srvDzIndex_ = 0;
		uint32_t srvDisplaceIndex_ = 0;
		uint32_t srvNormalFoamIndex_ = 0;

		/// ===RipplesSimulator=== ///
		std::unique_ptr<RippleSimulator> ripple_;

		/// ===OceanParams初期値=== ///
		OceanParams params_ = {
			kDefaultGridSize_,   // gridSize
			1000.0f,             // gridWidth
			0.0f,                // time
			10.0f,               // windowSpeed
			{ 1.0f, 0.0f },      // windDirection
			1.0f,                // amplitude
			1.0f,                // lambda
			0.0f,                // foamThreshold
			2.0f,                // rippleFoamStrength
			0.02f,               // rippleFoamThreshold
			0.0f                 // padding
		};
		OceanParams preParams_;

	private:
		/// <summary>
		/// FFT 計算用の 2D テクスチャを作り、指定スロットに UAV を登録する。
		/// </summary>
		void CreateTextureUAV(
			ID3D12Device* device,
			std::unique_ptr<BufferBase>& outResource,
			UAV& outUAV,
			int uavSlot,
			uint32_t width, uint32_t height,
			DXGI_FORMAT format = DXGI_FORMAT_R32G32B32A32_FLOAT);

		/// <summary>
		/// 指定したテクスチャを読み取るための SRV を作る。
		/// </summary>
		/// <param name="index">SRVインデックス。</param>
		void CreateTextureSRV(
			uint32_t index,
			std::unique_ptr<BufferBase>& outResource);

		/// <summary>
		/// FFT 計算パラメータをマップ済みの定数バッファに書き込む。
		/// </summary>
		void WriteOceanParams();

		/// <summary>
		/// 先行する UAV アクセスの完了を待つバリアを記録する。
		/// </summary>
		void UAVBarrier(ID3D12GraphicsCommandList* commandList, ID3D12Resource* resource);

		/// <summary>
		/// 指定したリソースの状態を切り替えるバリアを記録する。
		/// </summary>
		/// <param name="commandList">バリアを記録するコマンドリスト。</param>
		/// <param name="resource">状態を遷移するリソース。</param>
		/// <param name="before">遷移前のリソース状態。</param>
		/// <param name="after">遷移後のリソース状態。</param>
		void TransitionBarrier(
			ID3D12GraphicsCommandList* commandList,
			ID3D12Resource* resource,
			D3D12_RESOURCE_STATES before,
			D3D12_RESOURCE_STATES after);
	};
}
