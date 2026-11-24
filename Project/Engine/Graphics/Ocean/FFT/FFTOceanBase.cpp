#include "FFTOceanBase.h"
// CameraCommon
#include "Engine/Camera/Base/CameraCommon.h"
// SRVManager
#include "Engine/System/Managers/SRVManager.h"
#include "Engine/System/Managers/DSVManager.h"
#include "Engine/Graphics/OffScreen/OffScreenRenderer.h"
#include "Math/MatrixMath.h"
// Service
#include "Service/Locator.h"
#include "Service/Render.h"
// C++
#include <cassert>
#include <stdexcept>

namespace MiiEngine {
	///-------------------------------------------/// 
	/// デストラクタ
	///-------------------------------------------///
	FFTOceanBase::~FFTOceanBase() {
		// Unmapしてからリセット
		if (transformBuffer_ && transformBuffer_->GetBuffer()) {
			transformBuffer_->GetBuffer()->Unmap(0, nullptr);
		} 
		if (oceanBuffer_ && oceanBuffer_->GetBuffer()) {
			oceanBuffer_->GetBuffer()->Unmap(0, nullptr);
		}
		transformBuffer_.reset();
		oceanBuffer_.reset();
		if (sceneSrvIndex_ != 0) {
			srvManager_->Free(sceneSrvIndex_);
			srvManager_->Free(sceneSrvIndex_ + 1);
		}
	}

	///-------------------------------------------/// 
	/// 初期化
	///-------------------------------------------///
	void FFTOceanBase::Initialize(ID3D12Device* device) {
		assert(device);

		srvManager_ = Service::Locator::GetSRVManager();

		// 水面を描く直前の色と深度を別リソースに保存する。
		auto createSceneCopy = [device](ID3D12Resource* source, ID3D12Resource** copy) {
			const auto desc = source->GetDesc();
			D3D12_HEAP_PROPERTIES heap{};
			heap.Type = D3D12_HEAP_TYPE_DEFAULT;
			const HRESULT hr = device->CreateCommittedResource(
				&heap, D3D12_HEAP_FLAG_NONE, &desc,
				D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, IID_PPV_ARGS(copy));
			if (FAILED(hr)) {
				throw std::runtime_error("Failed to create a scene texture for shallow water");
			}
		};
		auto* sceneColor = Service::Locator::GetOffScreenRenderer()->GetSceneBuffer();
		auto* sceneDepth = Service::Locator::GetDSVManager()->GetDepthBuffer(0);
		createSceneCopy(sceneColor, sceneColorCopy_.GetAddressOf());
		createSceneCopy(sceneDepth, sceneDepthCopy_.GetAddressOf());
		sceneSrvIndex_ = srvManager_->AllocateContiguous(2);
		srvManager_->CreateSRVForTexture2D(sceneSrvIndex_, sceneColorCopy_.Get(), sceneColor->GetDesc().Format, 1);
		srvManager_->CreateSRVForTexture2D(sceneSrvIndex_ + 1, sceneDepthCopy_.Get(), DXGI_FORMAT_R24_UNORM_X8_TYPELESS, 1);

		// OceanRenderCBバッファ生成
		oceanBuffer_ = std::make_unique<BufferBase>();
		oceanBuffer_->Create(device, sizeof(OceanRenderCB));

		void* oceanMapped = nullptr;
		oceanBuffer_->GetBuffer()->Map(0, nullptr, &oceanMapped);
		oceanRenderCBData_ = static_cast<OceanRenderCB*>(oceanMapped);

		// TransformCBバッファ生成
		transformBuffer_ = std::make_unique<BufferBase>();
		transformBuffer_->Create(device, sizeof(TransformCB));

		void* transformMapped = nullptr;
		transformBuffer_->GetBuffer()->Map(0, nullptr, &transformMapped);
		transformCBData_ = static_cast<TransformCB*>(transformMapped);

		// 初期値書き込み
		WriteOceanRenderCB();
	}

	///-------------------------------------------/// 
	/// 更新
	///-------------------------------------------///
	void FFTOceanBase::Update(float spectrumGridWidth) {
		if (camera_) {
			oceanRenderCB_.inverseViewProjection = Math::Inverse4x4(camera_->GetViewProjectionMatrix());
			oceanRenderCB_.waterView = camera_->GetViewMatrix();
			oceanRenderCB_.viewProjection = camera_->GetViewProjectionMatrix();
		}
		WriteOceanRenderCB();
		WriteTransformCB(spectrumGridWidth);
	}

	void FFTOceanBase::CaptureScene(ID3D12GraphicsCommandList* commandList) {
		if (oceanRenderCB_.useShallowWater <= 0.5f) {
			return;
		}

		auto* color = Service::Locator::GetOffScreenRenderer()->GetSceneBuffer();
		auto* depth = Service::Locator::GetDSVManager()->GetDepthBuffer(0);
		D3D12_RESOURCE_BARRIER barriers[4]{};
		auto transition = [](ID3D12Resource* resource, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after) {
			D3D12_RESOURCE_BARRIER barrier{};
			barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
			barrier.Transition = {resource, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, before, after};
			return barrier;
		};
		barriers[0] = transition(color, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
		barriers[1] = transition(depth, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_COPY_SOURCE);
		barriers[2] = transition(sceneColorCopy_.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
		barriers[3] = transition(sceneDepthCopy_.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
		commandList->ResourceBarrier(_countof(barriers), barriers);
		commandList->CopyResource(sceneColorCopy_.Get(), color);
		commandList->CopyResource(sceneDepthCopy_.Get(), depth);
		for (auto& barrier : barriers) {
			const auto before = barrier.Transition.StateBefore;
			barrier.Transition.StateBefore = barrier.Transition.StateAfter;
			barrier.Transition.StateAfter = before;
		}
		commandList->ResourceBarrier(_countof(barriers), barriers);
	}

	///-------------------------------------------/// 
	/// バインド
	///-------------------------------------------///
	void FFTOceanBase::Bind(ID3D12GraphicsCommandList* commandList) {
		assert(commandList);
		assert(oceanBuffer_);
		assert(transformBuffer_);

		// SRVManagerからヒープを取得, 設定
		ID3D12DescriptorHeap* heaps[] = { srvManager_->GetDescriptorHeap() };
		commandList->SetDescriptorHeaps(1, heaps);

		// TransformCB（VS）
		commandList->SetGraphicsRootConstantBufferView(0, transformBuffer_->GetBuffer()->GetGPUVirtualAddress());
		// OceanRenderCB（PS）
		commandList->SetGraphicsRootConstantBufferView(1, oceanBuffer_->GetBuffer()->GetGPUVirtualAddress());
		/// ===テクスチャ３つは、FFTOceanRendererでバインド=== ///
		// [2] t0:DisplaceMap, t1:NormalFoamMap
		commandList->SetGraphicsRootDescriptorTable(2, srvManager_->GetGPUDescriptorHandle(srvDisplaceIndex_));
		// [3] t2:RippleTexture
		commandList->SetGraphicsRootDescriptorTable(3, srvManager_->GetGPUDescriptorHandle(srvRippleIndex_));
		// [4] t3:FoamTexture
		Service::Render::SetGraphicsRootDescriptorTable(commandList, 4, foamTextureName_);
		// [5] t4:Environment cubemap
		Service::Render::SetGraphicsRootDescriptorTable(commandList, 5, environmentMapName_);
		commandList->SetGraphicsRootDescriptorTable(6, srvManager_->GetGPUDescriptorHandle(sceneSrvIndex_));
	}

	///-------------------------------------------/// 
	/// Getter
	///-------------------------------------------///
	// OceanRenderCBの取得
	OceanRenderCB& FFTOceanBase::GetOceanRenderCB() {return oceanRenderCB_;}
	// TileScaleの取得
	float FFTOceanBase::GetTileScale() const {return tileScale_;}
	// Sizeの取得
	float FFTOceanBase::GetSize() const { return size_; }

	///-------------------------------------------/// 
	/// Setter
	///-------------------------------------------///
	// Cameraの設定
	void FFTOceanBase::SetCamera(CameraCommon* camera) {camera_ = camera;}
	// OceanRenderCBの設定
	void FFTOceanBase::SetOceanRenderCB(const OceanRenderCB& data) {oceanRenderCB_ = data;}
	// ワールド行列の設定
	void FFTOceanBase::SetWorldMatrix(const Matrix4x4& world) {worldMatrix_ = world;}
	// タイルスケールの設定
	void FFTOceanBase::SetTileScale(float tileScale) {tileScale_ = tileScale;}
	// サイズの設定
	void FFTOceanBase::SetSize(float size) {size_ = size;}
	// CS側のSRVインデックスを受け取る
	void FFTOceanBase::SetDisplaceSRVIndex(uint32_t index) { srvDisplaceIndex_ = index; }
	// CS側のSRVインデックスを受け取る
	void FFTOceanBase::SetNormalFoamSRVIndex(uint32_t index) { srvNormalFoamIndex_ = index; }
	// CS側のSRVインデックスを受け取る
	void FFTOceanBase::SetRippleSRVIndex(uint32_t index) { srvRippleIndex_ = index; }
	// 泡テクスチャ名の設定
	void FFTOceanBase::SetFoamTextureName(const std::string& name) { foamTextureName_ = name; }
	void FFTOceanBase::SetEnvironmentMapName(const std::string& name) { environmentMapName_ = name; }

	///-------------------------------------------/// 
	/// OceanRenderCBの書き込み処理
	///-------------------------------------------///
	void FFTOceanBase::WriteOceanRenderCB() {
		if (oceanRenderCBData_) {
			*oceanRenderCBData_ = oceanRenderCB_;
		}
	}

	///-------------------------------------------/// 
	/// TransformCBの書き込み処理
	///-------------------------------------------///
	void FFTOceanBase::WriteTransformCB(float spectrumGridWidth) {
		if (!transformCBData_ || !camera_) {
			return;
		}
		transformCBData_->world = worldMatrix_;
		transformCBData_->view = camera_->GetViewMatrix();
		transformCBData_->projection = camera_->GetProjectionMatrix();
		transformCBData_->cameraPos = camera_->GetTranslate();
		transformCBData_->size = size_;
		transformCBData_->tileScale = tileScale_;
		transformCBData_->longWaveAmplitude = oceanRenderCB_.longWaveAmplitude;
		transformCBData_->longWaveCycles = oceanRenderCB_.longWaveCycles;
		transformCBData_->longWaveSpeed = oceanRenderCB_.longWaveSpeed;
		transformCBData_->time = oceanRenderCB_.foamTime;
		transformCBData_->spectrumGridWidth = spectrumGridWidth;
	}
}
