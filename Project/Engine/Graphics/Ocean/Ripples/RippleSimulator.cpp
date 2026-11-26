#include "RippleSimulator.h"
#include "Engine/System/Managers/SRVManager.h"
#include "Service/Locator.h"
#include "Service/Render.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <stdexcept>

namespace MiiEngine {

    ///-------------------------------------------/// 
    /// デストラクタ
    ///-------------------------------------------///
    RippleSimulator::~RippleSimulator() {
		// Unmapしてからリセット
        if (paramsBuffer_ && paramsBuffer_->GetBuffer()) {
			paramsBuffer_->GetBuffer()->Unmap(0, nullptr);
        }
		for (auto& buffer : stepParamsBuffers_) {
			if (buffer && buffer->GetBuffer()) buffer->GetBuffer()->Unmap(0, nullptr);
		}
        if (injectionBuffer_ && injectionBuffer_->GetBuffer()) {
			injectionBuffer_->GetBuffer()->Unmap(0, nullptr);
        }
        paramsBuffer_.reset();
        injectionBuffer_.reset();

		// UAVリソースのリセット
        pingResource_.reset();
        pongResource_.reset();

		// SRVの解放
        if (srvManager_) {
            srvManager_->Free(uavIndices_[0]);
            srvManager_->Free(uavIndices_[1]);
            srvManager_->Free(srvPingIndex_);
			srvManager_->Free(srvPongIndex_);
        }
    }

    ///-------------------------------------------/// 
    /// SRVインデックスの取得
    ///-------------------------------------------///
    uint32_t RippleSimulator::GetCurrentSRVIndex() const {
        return (pingPong_ == 0) ? srvPingIndex_ : srvPongIndex_;
    }

    ///-------------------------------------------/// 
    /// グリッド幅の設定
    ///-------------------------------------------///
    void RippleSimulator::SetGridWidth(float gridWidth) {
        gridWidth_ = gridWidth;
        params_.cellSize = gridWidth_ / static_cast<float>(gridSize_);
    }

    ///-------------------------------------------/// 
    /// 初期化
    ///-------------------------------------------///
    void RippleSimulator::Initialize(ID3D12Device* device, uint32_t gridSize, float gridWidth) {
        // SRVの取得
        srvManager_ = Service::Locator::GetSRVManager();

        // グリッドサイズの取得
        gridSize_ = gridSize;
        gridWidth_ = gridWidth;

        /// ===RippleParamsの定数バッファ=== ///
        paramsBuffer_ = std::make_unique<BufferBase>();
        paramsBuffer_->Create(device, sizeof(RippleParams));
        void* m = nullptr;
        paramsBuffer_->GetBuffer()->Map(0, nullptr, &m);
        paramsData_ = static_cast<RippleParams*>(m);
		for (uint32_t i = 0; i < kMaxSimulationSteps_; ++i) {
			stepParamsBuffers_[i] = std::make_unique<BufferBase>();
			stepParamsBuffers_[i]->Create(device, sizeof(RippleParams));
			void* stepMapped = nullptr;
			stepParamsBuffers_[i]->GetBuffer()->Map(0, nullptr, &stepMapped);
			stepParamsData_[i] = static_cast<RippleParams*>(stepMapped);
		}

        injectionBuffer_ = std::make_unique<BufferBase>();
        injectionBuffer_->Create(device, sizeof(RippleInjectionArray));
        void* m2 = nullptr;
        injectionBuffer_->GetBuffer()->Map(0, nullptr, &m2);
        injectionData_ = static_cast<RippleInjectionArray*>(m2);

        /// ===UAVインデックス管理=== ///
        uint32_t base = srvManager_->AllocateContiguous(2);
        uavIndices_[0] = base;
        uavIndices_[1] = base + 1;
        // u0:Ping
        CreateTextureUAV(device, pingResource_, pingUAV_, 0, gridSize, gridSize, DXGI_FORMAT_R32G32_FLOAT);
        // u1:Pong
        CreateTextureUAV(device, pongResource_, pongUAV_, 1, gridSize, gridSize, DXGI_FORMAT_R32G32_FLOAT);

		// ClearUnorderedAccessViewFloat requires its CPU descriptor to come from a
		// non-shader-visible heap. Keep matching UAV descriptors separate from the
		// shader-visible descriptors used by compute dispatches.
		D3D12_DESCRIPTOR_HEAP_DESC clearHeapDesc{};
		clearHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		clearHeapDesc.NumDescriptors = 2;
		clearHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		const HRESULT clearHeapResult = device->CreateDescriptorHeap(&clearHeapDesc, IID_PPV_ARGS(&clearUavHeap_));
		if (FAILED(clearHeapResult)) {
			throw std::runtime_error("Failed to create a UAV descriptor heap for clearing ripple textures");
		}
		clearUavDescriptorSize_ = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
		D3D12_UNORDERED_ACCESS_VIEW_DESC clearUavDesc{};
		clearUavDesc.Format = DXGI_FORMAT_R32G32_FLOAT;
		clearUavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
		device->CreateUnorderedAccessView(pingResource_->GetBuffer(), nullptr, &clearUavDesc, clearUavHeap_->GetCPUDescriptorHandleForHeapStart());
		D3D12_CPU_DESCRIPTOR_HANDLE pongClearHandle = clearUavHeap_->GetCPUDescriptorHandleForHeapStart();
		pongClearHandle.ptr += clearUavDescriptorSize_;
		device->CreateUnorderedAccessView(pongResource_->GetBuffer(), nullptr, &clearUavDesc, pongClearHandle);

        // SRV(t3)
        uint32_t srvBase = srvManager_->AllocateContiguous(2);
        srvPingIndex_ = srvBase;
        srvPongIndex_ = srvBase + 1;
        // 
        srvManager_->CreateSRVForTexture2D(srvPingIndex_, pingResource_->GetBuffer(), DXGI_FORMAT_R32G32_FLOAT, 1);
        srvManager_->CreateSRVForTexture2D(srvPongIndex_, pongResource_->GetBuffer(), DXGI_FORMAT_R32G32_FLOAT, 1);

        // 初期値
        params_.gridSize = gridSize_;
        params_.cellSize = gridWidth_ / static_cast<float>(gridSize_);
        params_.waveSpeed = 50.0f;
        params_.damping = 0.890f;
        params_.pingPong = 0;
    }

    ///-------------------------------------------/// 
    /// 更新処理 
    ///-------------------------------------------///
    void RippleSimulator::Update(float deltaTime) {
        simulationAccumulator_ += (std::min)(deltaTime, kFixedTimeStep_ * kMaxSimulationSteps_);
        params_.deltaTime = kFixedTimeStep_;
        params_.pingPong = pingPong_;
        *paramsData_ = params_;
    }

    ///-------------------------------------------/// 
    /// 波紋シミュレーション
    ///-------------------------------------------///
    void RippleSimulator::Simulate(ID3D12GraphicsCommandList* commandList) {

        ClearResources(commandList);

        const uint32_t tg = (gridSize_ + kThreadGroupSize_ - 1) / kThreadGroupSize_;
        auto UAVTable = srvManager_->GetGPUDescriptorHandle(uavIndices_[0]);

        Service::Render::SetCSPSO(commandList, CSPipelineType::Ripples, L"SimulateRipple");
        commandList->SetComputeRootDescriptorTable(2, UAVTable);
        uint32_t steps = (std::min)(static_cast<uint32_t>(simulationAccumulator_ / kFixedTimeStep_), kMaxSimulationSteps_);
        for (uint32_t step = 0; step < steps; ++step) {
            RippleParams stepParams = params_;
            stepParams.pingPong = pingPong_;
            stepParams.deltaTime = kFixedTimeStep_;
            *stepParamsData_[step] = stepParams;
            commandList->SetComputeRootConstantBufferView(0, stepParamsBuffers_[step]->GetBuffer()->GetGPUVirtualAddress());
            commandList->Dispatch(tg, tg, 1);
            UAVBarrier(commandList, pingResource_->GetBuffer());
            UAVBarrier(commandList, pongResource_->GetBuffer());
            pingPong_ ^= 1;
        }
        simulationAccumulator_ -= steps * kFixedTimeStep_;
    }

    ///-------------------------------------------/// 
    /// 波紋の発生(複数対応)
    ///-------------------------------------------///
    void RippleSimulator::AddRipples(ID3D12GraphicsCommandList* commandList, const std::vector<RippleInjection>& ripples) {
        if (ripples.empty()) return;

        ClearResources(commandList);

        /// ===パラメーターの書き込み=== ///
        RippleInjectionArray injArray{};
        injArray.count = (std::min)(static_cast<uint32_t>(ripples.size()), 32u);
        for (uint32_t i = 0; i < injArray.count; ++i) {
            injArray.injections[i] = ripples[i];
        }
        *injectionData_ = injArray;

        // params
        params_.pingPong = pingPong_; // 現在書き込み対象に注入
        *paramsData_ = params_;

        const uint32_t tg = (gridSize_ + kThreadGroupSize_ - 1) / kThreadGroupSize_;
        auto CBV0 = paramsBuffer_->GetBuffer()->GetGPUVirtualAddress();
        auto CBV1 = injectionBuffer_->GetBuffer()->GetGPUVirtualAddress();
        auto UAVTable = srvManager_->GetGPUDescriptorHandle(uavIndices_[0]);

        Service::Render::SetCSPSO(commandList, CSPipelineType::Ripples, L"AddRipplePoint");
        commandList->SetComputeRootConstantBufferView(0, CBV0);
        commandList->SetComputeRootConstantBufferView(1, CBV1);
        commandList->SetComputeRootDescriptorTable(2, UAVTable);
        commandList->Dispatch(tg, tg, 1);

        UAVBarrier(commandList, pingResource_->GetBuffer());
        UAVBarrier(commandList, pongResource_->GetBuffer());
    }

    void RippleSimulator::ClearResources(ID3D12GraphicsCommandList* commandList) {
        if (resourcesCleared_) return;
        ID3D12DescriptorHeap* heaps[] = { srvManager_->GetDescriptorHeap() };
        commandList->SetDescriptorHeaps(1, heaps);
        const float clearValue[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        commandList->ClearUnorderedAccessViewFloat(
            srvManager_->GetGPUDescriptorHandle(uavIndices_[0]),
            clearUavHeap_->GetCPUDescriptorHandleForHeapStart(),
            pingResource_->GetBuffer(), clearValue, 0, nullptr);
		D3D12_CPU_DESCRIPTOR_HANDLE pongClearHandle = clearUavHeap_->GetCPUDescriptorHandleForHeapStart();
		pongClearHandle.ptr += clearUavDescriptorSize_;
        commandList->ClearUnorderedAccessViewFloat(
            srvManager_->GetGPUDescriptorHandle(uavIndices_[1]),
            pongClearHandle,
            pongResource_->GetBuffer(), clearValue, 0, nullptr);
        UAVBarrier(commandList, pingResource_->GetBuffer());
        UAVBarrier(commandList, pongResource_->GetBuffer());
        resourcesCleared_ = true;
    }

	///-------------------------------------------/// 
	/// リソースの状態をSRVに遷移 
	///-------------------------------------------///
	void RippleSimulator::TransitionToSRV(ID3D12GraphicsCommandList* commandList) {
		// GetCurrentSRVIndex() と対応するリソースを遷移する。
		ID3D12Resource* target = (pingPong_ == 0) ? pingResource_->GetBuffer() : pongResource_->GetBuffer();

		// SRV状態に遷移
        TransitionBarrier(commandList, target, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    }

	///-------------------------------------------/// 
	/// リソースの状態をUAVに遷移 
	///-------------------------------------------///
	void RippleSimulator::TransitionToUAV(ID3D12GraphicsCommandList * commandList) {
		// GetCurrentSRVIndex() と対応するリソースを遷移する。
		ID3D12Resource* target = (pingPong_ == 0) ? pingResource_->GetBuffer() : pongResource_->GetBuffer();

		// UAV状態に遷移
        TransitionBarrier(commandList, target, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    }

    ///-------------------------------------------/// 
    /// テクスチャUAVリソースの生成
    ///-------------------------------------------///
    void RippleSimulator::CreateTextureUAV(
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
    /// UAVバリア
    ///-------------------------------------------///
    void RippleSimulator::UAVBarrier(ID3D12GraphicsCommandList* commandList, ID3D12Resource* resource) {
        D3D12_RESOURCE_BARRIER barrier = {};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
        barrier.UAV.pResource = resource;
        commandList->ResourceBarrier(1, &barrier);
    }

    ///-------------------------------------------/// 
    /// リソース状態の遷移バリア 
    ///-------------------------------------------///
    void RippleSimulator::TransitionBarrier(
        ID3D12GraphicsCommandList* commandList, 
        ID3D12Resource* resource, 
        D3D12_RESOURCE_STATES before, 
        D3D12_RESOURCE_STATES after) {

        D3D12_RESOURCE_BARRIER b = {};
        b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        b.Transition.pResource = resource;
        b.Transition.StateBefore = before;
        b.Transition.StateAfter = after;
        b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        commandList->ResourceBarrier(1, &b);
    }
}
