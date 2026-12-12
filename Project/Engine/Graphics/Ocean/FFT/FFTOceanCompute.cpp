///===Include===///
// 対応するヘッダー
#include "FFTOceanCompute.h"
// SRVManager
#include "Engine/System/Managers/SRVManager.h"
// Service
#include "Service/Locator.h"
#include "Service/Render.h"
// C++ 標準ライブラリ
#include <cassert>

namespace MiiEngine {
	///-------------------------------------------///
	/// FFT 計算パラメータを設定し、グリッド幅を波紋側と同期する
	///-------------------------------------------///
	void FFTOceanCompute::SetOceanParams(const OceanParams& params) {
		// グリッド幅が変わったら波紋側のセル幅も更新する。
		if (ripple_ && params.gridWidth != params_.gridWidth) {
			ripple_->SetGridWidth(params.gridWidth);
		}
		params_ = params;
	}

	///-------------------------------------------///
	/// FFT 計算パラメータのグリッドサイズを設定する
	///-------------------------------------------///
	void FFTOceanCompute::SetGridSize(uint32_t gridSize) { params_.gridSize = gridSize; }

	///-------------------------------------------///
	/// 海面の変位マップを返す
	///-------------------------------------------///
	ID3D12Resource* FFTOceanCompute::GetDisplacementMap() const { return displaceResource_->GetBuffer(); }

	///-------------------------------------------///
	/// 法線と泡を格納したマップを返す
	///-------------------------------------------///
	ID3D12Resource* FFTOceanCompute::GetNormalFoamMap() const { return normalFoamResource_->GetBuffer(); }

	///-------------------------------------------///
	/// FFT 計算パラメータへの参照を返す
	///-------------------------------------------///
	OceanParams& FFTOceanCompute::GetOceanParams() { return params_; }

	///-------------------------------------------///
	/// 変位マップの SRV インデックスを返す
	///-------------------------------------------///
	uint32_t FFTOceanCompute::GetSRVDisplaceIndex() const { return srvDisplaceIndex_; }

	///-------------------------------------------///
	/// 法線と泡のマップの SRV インデックスを返す
	///-------------------------------------------///
	uint32_t FFTOceanCompute::GetSRVNormalFoamIndex() const { return srvNormalFoamIndex_; }

	///-------------------------------------------///
	/// 波紋シミュレーターを返す
	///-------------------------------------------///
	RippleSimulator* FFTOceanCompute::GetRippleSimulator() const { return ripple_.get(); }

	///-------------------------------------------///
	/// 波紋シミュレーターと FFT 計算用のリソースを解放する
	///-------------------------------------------///
	FFTOceanCompute::~FFTOceanCompute() {
		// RippleSimulatorのリセット
		ripple_.reset();

		// Unmapしてからリセット
		if (oceanParamsBuffer_ && oceanParamsBuffer_->GetBuffer()) {
			oceanParamsBuffer_->GetBuffer()->Unmap(0, nullptr);
		}
		oceanParamsBuffer_.reset();

		// UAVリソースのリセット
		h0Resource_.reset();
		hktResource_.reset();
		dxResource_.reset();
		dzResource_.reset();
		pingResource_.reset();
		pongResource_.reset();
		displaceResource_.reset();
		normalFoamResource_.reset();

		// SRVの解放
		if (srvManager_) {
			srvManager_->Free(uavIndices_[0]);
			srvManager_->Free(uavIndices_[1]);
			srvManager_->Free(uavIndices_[2]);
			srvManager_->Free(uavIndices_[3]);
			srvManager_->Free(uavIndices_[4]);
			srvManager_->Free(uavIndices_[5]);
			srvManager_->Free(uavIndices_[6]);
			srvManager_->Free(uavIndices_[7]);
			srvManager_->Free(srvHeightIndex_);
			srvManager_->Free(srvDxIndex_);
			srvManager_->Free(srvDzIndex_);
			srvManager_->Free(srvDisplaceIndex_);
			srvManager_->Free(srvNormalFoamIndex_);
		}
	}

	///-------------------------------------------///
	/// FFT 計算用のバッファとテクスチャを作り、波紋シミュレーターを初期化する
	///-------------------------------------------///
	void FFTOceanCompute::Initialize(ID3D12Device* device, int gridSize) {
		assert(device);

		// SRVManagerを取得
		srvManager_ = Service::Locator::GetSRVManager();

		// グリッドサイズ設定
		params_.gridSize = gridSize;
		const uint32_t N = params_.gridSize;

		// FFT 計算パラメータの定数バッファを作成してマップする。
		oceanParamsBuffer_ = std::make_unique<BufferBase>();
		oceanParamsBuffer_->Create(device, sizeof(OceanParams)); {
			void* mapped = nullptr;
			oceanParamsBuffer_->GetBuffer()->Map(0, nullptr, &mapped);
			oceanParamsData_ = static_cast<OceanParams*>(mapped);
		}

		// 計算で書き込むテクスチャ用に u0〜u7 の連続した UAV を確保する。
		uint32_t baseUAVIndex = srvManager_->AllocateContiguous(8);
		for (int i = 0; i < 8; ++i) {
			uavIndices_[i] = baseUAVIndex + i;
		}

		// u0: H0Texture
		CreateTextureUAV(device, h0Resource_, h0UAV_, 0, N, N);

		// u1: HktTexture
		CreateTextureUAV(device, hktResource_, hktUAV_, 1, N, N);

		// u2: DxTexture
		CreateTextureUAV(device, dxResource_, dxUAV_, 2, N, N);

		// u3: DzTexture
		CreateTextureUAV(device, dzResource_, dzUAV_, 3, N, N);

		// u4: PingTexture
		CreateTextureUAV(device, pingResource_, pingUAV_, 4, N, N);

		// u5: PongTexture
		CreateTextureUAV(device, pongResource_, pongUAV_, 5, N, N);

		// u6: DisplaceMap
		CreateTextureUAV(device, displaceResource_, displaceUAV_, 6, N, N);

		// u7: NormalFoamMap
		CreateTextureUAV(device, normalFoamResource_, normalFoamUAV_, 7, N, N);

		// 逆 FFT の結果を計算シェーダーから読み取るため、t0〜t2 の SRV を確保する。
		uint32_t baseSRVIndex = srvManager_->AllocateContiguous(3);
		srvHeightIndex_ = baseSRVIndex;
		srvDxIndex_ = baseSRVIndex + 1;
		srvDzIndex_ = baseSRVIndex + 2;

		// 変位・法線・泡のマップに描画用の SRV を割り当てる。
		uint32_t baseSRVDisplace = srvManager_->AllocateContiguous(2);
		srvDisplaceIndex_ = baseSRVDisplace;      // t0
		srvNormalFoamIndex_ = baseSRVDisplace + 1;  // t1

		// srvHeightIndex（t0）
		CreateTextureSRV(srvHeightIndex_, pingResource_);

		// srvDxIndex（t1）
		CreateTextureSRV(srvDxIndex_, dxResource_);

		// srvDzIndex（t2）
		CreateTextureSRV(srvDzIndex_, dzResource_);

		// srvDisplaceIndex（t0:VS）
		CreateTextureSRV(srvDisplaceIndex_, displaceResource_);

		// srvNormalFoamIndex（t1:VS）
		CreateTextureSRV(srvNormalFoamIndex_, normalFoamResource_);

		// 初期値書き込み
		WriteOceanParams();
		preParams_ = params_;

		// 海面と同じグリッドで波紋シミュレーターを初期化する。
		ripple_ = std::make_unique<RippleSimulator>();
		ripple_->Initialize(device, N, params_.gridWidth);
	}

	///-------------------------------------------///
	/// 計算時刻と波紋を更新し、波の設定変更に応じてスペクトルの再生成を予約する
	///-------------------------------------------///
	void FFTOceanCompute::Update(float deltaTime) {
		// 経過時間の更新
		elapsedTime_ += deltaTime;
		params_.time = elapsedTime_;

		// rippleの更新処理
		ripple_->Update(deltaTime);

		// スペクトルに影響するパラメータが変更されたか検知
		if (params_.gridWidth != preParams_.gridWidth ||
			params_.windowSpeed != preParams_.windowSpeed ||
		    params_.windDirection.x != preParams_.windDirection.x ||
			params_.windDirection.y != preParams_.windDirection.y ||
		    params_.amplitude != preParams_.amplitude ||
			params_.gridSize != preParams_.gridSize ||
			params_.lambda != preParams_.lambda ||
			params_.foamThreshold != preParams_.foamThreshold) {

			// InitSpectrum を再実行させる
			isInitialized_ = false;
			preParams_ = params_;
		}

		WriteOceanParams();
	}

	///-------------------------------------------///
	/// 波のスペクトルを逆 FFT にかけ、描画用の変位・法線・泡を生成する
	///-------------------------------------------///
	void FFTOceanCompute::Dispatch(ID3D12GraphicsCommandList* commandList) {
		assert(commandList);

		// SRVManagerからヒープを取得, 設定
		ID3D12DescriptorHeap* heaps[] = { srvManager_->GetDescriptorHeap() };
		commandList->SetDescriptorHeaps(1, heaps);

		// グリッドの大きさからディスパッチ数と逆 FFT の段数を求める。
		const uint32_t N = params_.gridSize;
		const uint32_t threadGroupX = (N + kThreadGroupSize_ - 1) / kThreadGroupSize_;
		const uint32_t threadGroupY = threadGroupX;
		const uint32_t stages = static_cast<uint32_t>(std::log2(static_cast<float>(N)));

		auto CBV0 = oceanParamsBuffer_->GetBuffer()->GetGPUVirtualAddress();

		auto UAVTable = srvManager_->GetGPUDescriptorHandle(uavIndices_[0]);

		// 初回と波の設定変更後に、初期スペクトルを生成する。
		if (!isInitialized_) {
			Service::Render::SetCSPSO(commandList, CSPipelineType::FFTOcean, L"InitSpectrum");
			commandList->SetComputeRootConstantBufferView(0, CBV0);
			commandList->SetComputeRootDescriptorTable(2, UAVTable);
			commandList->Dispatch(threadGroupX, threadGroupY, 1);
			UAVBarrier(commandList, h0Resource_->GetBuffer());
			isInitialized_ = true;
		}

		// 現在時刻の高さと水平変位のスペクトルを更新する。
		Service::Render::SetCSPSO(commandList, CSPipelineType::FFTOcean, L"UpdateSpectrum");
		commandList->SetComputeRootConstantBufferView(0, CBV0);
		commandList->SetComputeRootDescriptorTable(2, UAVTable);
		commandList->Dispatch(threadGroupX, threadGroupY, 1);
		UAVBarrier(commandList, hktResource_->GetBuffer());
		UAVBarrier(commandList, dxResource_->GetBuffer());
		UAVBarrier(commandList, dzResource_->GetBuffer());

		// 逆 FFT の各パスを実行するため、共通のディスパッチ処理を用意する。
		auto dispatchIFFT = [&](const wchar_t* kernel, uint32_t stage,
			uint32_t pingPong, uint32_t direction, uint32_t inputSource) {
			const uint32_t constants[] = {stage, pingPong, direction, inputSource};
			Service::Render::SetCSPSO(commandList, CSPipelineType::FFTOcean, kernel);
			commandList->SetComputeRootConstantBufferView(0, CBV0);
			commandList->SetComputeRoot32BitConstants(1, _countof(constants), constants, 0);
			commandList->SetComputeRootDescriptorTable(2, UAVTable);
			commandList->Dispatch(threadGroupX, threadGroupY, 1);
		};

		// 水平変位を先に逆変換して保存し、高さの最終結果を Ping に残す。
		const uint32_t sources[] = {1u, 2u, 0u};
		for (uint32_t inputSource : sources) {
			// スペクトルをビット反転順に並べ替える。
			dispatchIFFT(L"BitReverseSpectrum", 0, 0, 0, inputSource);
			UAVBarrier(commandList, pingResource_->GetBuffer());

			// 行と列を順に逆変換し、段ごとに入出力テクスチャを交換する。
			uint32_t pingPong = 0;
			for (uint32_t direction = 0; direction < 2; ++direction) {
				for (uint32_t stage = 0; stage < stages; ++stage) {
					dispatchIFFT(L"ButterflyIFFT", stage, pingPong, direction, inputSource);
					UAVBarrier(commandList, pingResource_->GetBuffer());
					UAVBarrier(commandList, pongResource_->GetBuffer());
					pingPong ^= 1;
				}
			}

			// 水平変位の結果を対応するテクスチャに退避する。
			if (inputSource != 0) {
				dispatchIFFT(L"SaveIFFTResult", 0, 0, 0, inputSource);
				UAVBarrier(commandList, (inputSource == 1 ? dxResource_ : dzResource_)->GetBuffer());
				UAVBarrier(commandList, pingResource_->GetBuffer());
			}
		}

		// 波紋を更新し、海面の変位とは別のテクスチャに保持する。
		ripple_->Simulate(commandList);

		// 逆 FFT の結果を変位の合成で読み取れる状態に遷移する。
		TransitionBarrier(commandList, pingResource_->GetBuffer(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
		TransitionBarrier(commandList, dxResource_->GetBuffer(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
		TransitionBarrier(commandList, dzResource_->GetBuffer(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);

		// RippleMap を SRV に遷移
		ripple_->TransitionToSRV(commandList);

		// 高さと X・Z の変位を１枚の変位マップへまとめる。
		Service::Render::SetCSPSO(commandList, CSPipelineType::FFTOcean, L"AssembleDisplacement");
		commandList->SetComputeRootConstantBufferView(0, CBV0);
		commandList->SetComputeRootDescriptorTable(2, UAVTable);

		// t0〜t2 を DescriptorTable でセット
		commandList->SetComputeRootDescriptorTable(3, srvManager_->GetGPUDescriptorHandle(srvHeightIndex_));
		commandList->Dispatch(threadGroupX, threadGroupY, 1);
		UAVBarrier(commandList, displaceResource_->GetBuffer());

		// 変位の差分から法線と泡の強度を計算し、描画用マップに格納する。
		Service::Render::SetCSPSO(commandList, CSPipelineType::FFTOcean, L"ComputeNormalFoam");
		commandList->SetComputeRootConstantBufferView(0, CBV0);
		commandList->SetComputeRootDescriptorTable(2, UAVTable);
		commandList->Dispatch(threadGroupX, threadGroupY, 1);
		UAVBarrier(commandList, normalFoamResource_->GetBuffer());

		// SRV → UAV に戻す（次フレームでまた書き込むため）
		TransitionBarrier(commandList, pingResource_->GetBuffer(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		TransitionBarrier(commandList, dxResource_->GetBuffer(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		TransitionBarrier(commandList, dzResource_->GetBuffer(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

		// DisplaceMap と NormalFoamMap を UAV → SRV に遷移（レンダリングで使用するため）
		TransitionBarrier(commandList, displaceResource_->GetBuffer(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		TransitionBarrier(commandList, normalFoamResource_->GetBuffer(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	}

	///-------------------------------------------///
	/// 変位と法線・泡のマップを次回の計算で書き込める状態に戻す
	///-------------------------------------------///
	void FFTOceanCompute::ResetResourceStatesForNextFrame(ID3D12GraphicsCommandList* commandList) {

		// RippleMap を UAV に戻す
		ripple_->TransitionToUAV(commandList);

		// SRV->UAVに遷移
		TransitionBarrier(commandList, displaceResource_->GetBuffer(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		TransitionBarrier(commandList, normalFoamResource_->GetBuffer(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	}

	///-------------------------------------------///
	/// FFT 計算用の 2D テクスチャを作り、指定スロットに UAV を登録する
	///-------------------------------------------///
	void FFTOceanCompute::CreateTextureUAV(
		ID3D12Device* device,
		std::unique_ptr<BufferBase>& outResource,
		UAV& outUAV,
		int uavSlot,
		uint32_t width, uint32_t height,
		DXGI_FORMAT format) {

		HRESULT hr;

		// Texture2D リソースとして作成
		D3D12_RESOURCE_DESC texDesc{};
		texDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		texDesc.Width = width;
		texDesc.Height = height;
		texDesc.DepthOrArraySize = 1;
		texDesc.MipLevels = 1;
		texDesc.Format = format; // RWTexture2D<float4>
		texDesc.SampleDesc.Count = 1;
		texDesc.SampleDesc.Quality = 0;
		texDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
		texDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

		D3D12_HEAP_PROPERTIES heapProps{};
		heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

		// Texture2Dリソースを直接作成
		ComPtr<ID3D12Resource> resource;
		hr = device->CreateCommittedResource(
			&heapProps,
			D3D12_HEAP_FLAG_NONE,
			&texDesc,
			D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
			nullptr,
			IID_PPV_ARGS(&resource)
		);
		assert(SUCCEEDED(hr));

		// BufferBaseにリソースを渡す
		outResource = std::make_unique<BufferBase>();
		outResource->SetBuffer(resource.Get());

		// UAVの作成
		outUAV.CreateAsTexture2D(
			device,
			outResource->GetBuffer(),
			format,
			srvManager_->GetCPUDescriptorHandle(uavIndices_[uavSlot])
		);
	}

	///-------------------------------------------///
	/// 指定したテクスチャを読み取るための SRV を作る
	///-------------------------------------------///
	void FFTOceanCompute::CreateTextureSRV(uint32_t index, std::unique_ptr<BufferBase>& outResource) {
		// SRVの生成処理を実装
		srvManager_->CreateSRVForTexture2D(
			index,
			outResource->GetBuffer(),
			DXGI_FORMAT_R32G32B32A32_FLOAT,
			1
		);
	}

	///-------------------------------------------///
	/// FFT 計算パラメータをマップ済みの定数バッファに書き込む
	///-------------------------------------------///
	void FFTOceanCompute::WriteOceanParams() {
		if (oceanParamsData_) {
			*oceanParamsData_ = params_;
		}
	}

	///-------------------------------------------///
	/// 先行する UAV アクセスの完了を待つバリアを記録する
	///-------------------------------------------///
	void FFTOceanCompute::UAVBarrier(ID3D12GraphicsCommandList* commandList, ID3D12Resource* resource) {
		D3D12_RESOURCE_BARRIER barrier = {};
		barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
		barrier.UAV.pResource = resource;
		commandList->ResourceBarrier(1, &barrier);
	}

	///-------------------------------------------///
	/// 指定したリソースの状態を切り替えるバリアを記録する
	///-------------------------------------------///
	void FFTOceanCompute::TransitionBarrier(ID3D12GraphicsCommandList* commandList, ID3D12Resource* resource, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after) {
		D3D12_RESOURCE_BARRIER b = {};
		b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		b.Transition.pResource = resource;
		b.Transition.StateBefore = before;
		b.Transition.StateAfter = after;
		b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		commandList->ResourceBarrier(1, &b);
	}
}
