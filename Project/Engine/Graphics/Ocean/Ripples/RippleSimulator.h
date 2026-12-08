#pragma once
/// ===include=== ///
#include <Engine/Graphics/Base/BufferBase.h>
#include <Engine/Graphics/Base/UAV.h>
#include <Engine/DataInfo/OceanData.h>
// c++
#include <memory>
#include <array>
#include <d3d12.h>
#include <wrl.h>

namespace MiiEngine {

	class SRVManager;

	///=====================================================///
	/// 波紋シミュレーター
	///=====================================================///
	class RippleSimulator {
	public:
		/// <summary>
		/// 波紋シミュレーションの初期化前の状態を作る。
		/// </summary>
		RippleSimulator() = default;

		/// <summary>
		/// 定数バッファのマップを解除し、波紋のディスクリプタを解放する。
		/// </summary>
		~RippleSimulator();

		/// <summary>
		/// 波紋のグリッド、定数バッファ、読み書き用のテクスチャを初期化する。
		/// </summary>
		/// <param name="device">初期化に使用するDirect3D 12デバイス。</param>
		/// <param name="gridSize">グリッドのサイズ。</param>
		/// <param name="gridWidth">グリッドの幅。</param>
		void Initialize(ID3D12Device* device, uint32_t gridSize, float gridWidth);

		/// <summary>
		/// 実行待ちの時間を積算し、波紋の計算パラメータを更新する。
		/// </summary>
		/// <param name="deltaTime">前回の更新からの経過時間（秒単位）。</param>
		void Update(float deltaTime);

		/// <summary>
		/// 積算した時間に応じて波紋を固定時間刻みで進める。
		/// </summary>
		void Simulate(ID3D12GraphicsCommandList* commandList);

		/// <summary>
		/// 指定された複数の UV 座標に波紋を加える。
		/// </summary>
		/// <param name="commandList">コマンドリスト</param>
		/// <param name="ripples">波紋情報のリスト</param>
		void AddRipples(ID3D12GraphicsCommandList* commandList, const std::vector<RippleInjection>& ripples);

		/// <summary>
		/// 現在の波紋テクスチャをシェーダーから読み取れる状態に遷移する。
		/// </summary>
		/// <param name="commandList">遷移を記録するコマンド リスト。</param>
		void TransitionToSRV(ID3D12GraphicsCommandList* commandList);

		/// <summary>
		/// 現在の波紋テクスチャを計算で書き込める状態に遷移する。
		/// </summary>
		/// <param name="commandList">遷移コマンドを記録するコマンドリスト。</param>
		void TransitionToUAV(ID3D12GraphicsCommandList* commandList);

	public: /// ===Getter=== ///
		/// <summary>
		/// 現在の波紋テクスチャの SRV インデックスを返す。
		/// </summary>
		uint32_t GetCurrentSRVIndex() const;

		/// <summary>
		/// 波紋の伝播速度を返す。
		/// </summary>
		float GetWaveSpeed() const { return params_.waveSpeed; }

		/// <summary>
		/// 波紋の減衰係数を返す。
		/// </summary>
		float GetDamping() const { return params_.damping; }

		/// <summary>
		/// グリッドのワールド幅を設定し、１セルの大きさを更新する。
		/// </summary>
		void SetGridWidth(float gridWidth);

	public: /// ===Setter=== ///
		/// <summary>
		/// 波紋の伝播速度を設定する。
		/// </summary>
		void SetWaveSpeed(float speed) { params_.waveSpeed = speed; }

		/// <summary>
		/// 波紋の減衰係数を設定する。
		/// </summary>
		void SetDamping(float damping) { params_.damping = damping; }

	private:
		// スレッドグループサイズ
		static constexpr uint32_t kThreadGroupSize_ = 16;
		static constexpr float kFixedTimeStep_ = 1.0f / 60.0f;
		static constexpr uint32_t kMaxSimulationSteps_ = 8;

		uint32_t gridSize_ = 256;
		float    gridWidth_ = 1000.0f;
		uint32_t pingPong_ = 0;
		float simulationAccumulator_ = 0.0f;
		bool resourcesCleared_ = false;

		// SRV管理クラスへのポインタ
		SRVManager* srvManager_ = nullptr;

		// 定数バッファ
		std::unique_ptr<BufferBase> paramsBuffer_;
		RippleParams* paramsData_ = nullptr;
		std::array<std::unique_ptr<BufferBase>, kMaxSimulationSteps_> stepParamsBuffers_;
		std::array<RippleParams*, kMaxSimulationSteps_> stepParamsData_{};

		std::unique_ptr<BufferBase> injectionBuffer_;
		RippleInjectionArray* injectionData_ = nullptr;

		// Ping/Pong テクスチャ
		std::unique_ptr<BufferBase> pingResource_;
		UAV pingUAV_;
		std::unique_ptr<BufferBase> pongResource_;
		UAV pongUAV_;
		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> clearUavHeap_;
		uint32_t clearUavDescriptorSize_ = 0;

		uint32_t uavIndices_[2] = {};
		uint32_t srvPingIndex_ = 0;
		uint32_t srvPongIndex_ = 0;

		// 波紋シミュレーションのパラメータ初期化
		RippleParams params_{};

	private:
		/// <summary>
		/// 波紋を格納する 2D テクスチャを作り、指定スロットに UAV を登録する。
		/// </summary>
		/// <param name="device">Direct3D 12デバイスへのポインタ。</param>
		/// <param name="outResource">作成されたバッファリソースの出力パラメータ。</param>
		/// <param name="outUAV">作成されたUAVの出力パラメータ。</param>
		/// <param name="uavSlot">UAVのスロットインデックス。</param>
		/// <param name="width">テクスチャの幅。</param>
		/// <param name="height">テクスチャの高さ。</param>
		/// <param name="format">テクスチャのピクセルフォーマット（デフォルトはDXGI_FORMAT_R32G32B32A32_FLOAT）。</param>
		void CreateTextureUAV(
			ID3D12Device* device,
			std::unique_ptr<BufferBase>& outResource,
			UAV& outUAV,
			int uavSlot,
			uint32_t width, uint32_t height,
			DXGI_FORMAT format = DXGI_FORMAT_R32G32B32A32_FLOAT);

		/// <summary>
		/// 先行する UAV アクセスの完了を待つバリアを記録する。
		/// </summary>
		/// <param name="commandList">バリアを記録するグラフィックスコマンドリスト。</param>
		/// <param name="resource">バリアを設定する対象のリソース。</param>
		void UAVBarrier(ID3D12GraphicsCommandList* commandList, ID3D12Resource* resource);

		/// <summary>
		/// 初回実行時に読み書き両方の波紋テクスチャをゼロにする。
		/// </summary>
		void ClearResources(ID3D12GraphicsCommandList* commandList);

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
