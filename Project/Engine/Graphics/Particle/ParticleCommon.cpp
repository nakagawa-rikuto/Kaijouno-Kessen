///===Include===///
// 対応するヘッダー
#include "ParticleCommon.h"
// エンジン
#include "Engine/Core/DXCommon.h"
// 数学
#include "Math/MatrixMath.h"
// サービス
#include "Service/Locator.h"
#include "Service/Render.h"
// C++ 標準ライブラリ
#include <cstring>
#include <stdexcept>

namespace MiiEngine {
	namespace {
		///-------------------------------------------///
		/// 指定したヒープと初期状態で Direct3D 12 のバッファを作る
		///-------------------------------------------///
		ComPtr<ID3D12Resource> CreateBuffer(ID3D12Device* device, UINT64 bytes, D3D12_HEAP_TYPE heapType,
			D3D12_RESOURCE_FLAGS flags, D3D12_RESOURCE_STATES state) {
			// ヒープ種別とバッファのサイズ、用途をリソース記述子に設定する。
			D3D12_HEAP_PROPERTIES heap{};
			heap.Type = heapType;
			D3D12_RESOURCE_DESC desc{};
			desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
			desc.Width = bytes;
			desc.Height = 1;
			desc.DepthOrArraySize = 1;
			desc.MipLevels = 1;
			desc.SampleDesc.Count = 1;
			desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
			desc.Flags = flags;

			// 指定された初期状態でリソースを確保する。
			ComPtr<ID3D12Resource> resource;
			if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
				state, nullptr, IID_PPV_ARGS(&resource)))) {
				throw std::runtime_error("Failed to create a GPU particle buffer");
			}
			return resource;
		}
	}

	///-------------------------------------------///
	/// 描画用マテリアルと交互に読み書きする粒子バッファを作る
	///-------------------------------------------///
	void ParticleCommon::Initialize(ID3D12Device* device, uint32_t capacity) {
		// ライティングなしの描画マテリアルを作る。
		material_ = std::make_unique<Material3D>();
		material_->Create(device, sizeof(MaterialData3D));
		MaterialData3D* data = nullptr;
		material_->GetBuffer()->Map(0, nullptr, reinterpret_cast<void**>(&data));
		data->color = { 1.0f, 1.0f, 1.0f, 1.0f };
		data->enableLighting = false;
		data->uvTransform = Math::MakeIdentity4x4();

		// アップロード領域の各オフセットを 16 バイト境界にそろえる。
		const UINT64 particleBytes = sizeof(ParticleData) * static_cast<UINT64>(capacity);
		const UINT64 sourceBytes = sizeof(uint32_t) * static_cast<UINT64>(capacity);
		spawnOffset_ = (sourceBytes + 15u) & ~UINT64{15};
		programOffset_ = (spawnOffset_ + particleBytes + 15u) & ~UINT64{15};

		// GPU が読み書きする粒子バッファを 2 枚確保する。
		for (auto& buffer : particleBuffers_) {
			buffer = CreateBuffer(device, particleBytes, D3D12_HEAP_TYPE_DEFAULT,
				D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COMMON);
		}
	}

	///-------------------------------------------///
	/// 更新用データを GPU に転送し、粒子の計算を実行して読み取り先を切り替える
	///-------------------------------------------///
	void ParticleCommon::Simulate(ID3D12GraphicsCommandList* commandList, const ParticleStep& step) {
		// 完了フレームに合わせて、再利用できるアップロード領域を選ぶ。
		auto* dx = Service::Locator::GetDXCommon();
		const uint64_t frame = dx->GetCompletedFrame();
		if (frame != uploadFrame_) {
			uploadFrame_ = frame;
			nextUpload_ = 0;
		}
		if (nextUpload_ == uploads_.size()) {
			uploads_.push_back(CreateBuffer(dx->GetDevice(), programOffset_ + sizeof(ParticleUpdateProgram), D3D12_HEAP_TYPE_UPLOAD,
				D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_GENERIC_READ));
		}
		auto* upload = uploads_[nextUpload_++].Get();
		char* mapped = nullptr;
		const D3D12_RANGE noRead{ 0, 0 };
		if (FAILED(upload->Map(0, &noRead, reinterpret_cast<void**>(&mapped)))) {
			throw std::runtime_error("Failed to map GPU particle inputs");
		}

		// 生存粒子の参照、新規粒子、必要な更新プログラムをアップロード領域へコピーする。
		const size_t sourceBytes = step.sources.size() * sizeof(uint32_t);
		const bool ordered = (step.constants.flags & ParticleStepConstants::OrderedUpdate) != 0;
		const size_t particleEnd = step.spawns.empty() ? sourceBytes :
			static_cast<size_t>(spawnOffset_) + step.spawns.size() * sizeof(ParticleData);
		std::memcpy(mapped, step.sources.data(), sourceBytes);
		if (!step.spawns.empty()) {
			std::memcpy(mapped + spawnOffset_, step.spawns.data(), step.spawns.size() * sizeof(ParticleData));
		}
		if (ordered) std::memcpy(mapped + programOffset_, &step.program, sizeof(step.program));
		const D3D12_RANGE written{ 0, ordered ? static_cast<size_t>(programOffset_) + sizeof(step.program) : particleEnd };
		upload->Unmap(0, &written);

		// 読み取り側と別の粒子バッファを書き込み可能な状態に遷移する。
		const size_t writeBuffer = 1 - readBuffer_;
		auto* output = particleBuffers_[writeBuffer].Get();
		D3D12_RESOURCE_BARRIER transition{};
		transition.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;

		// COMMON からも、昇格可能な読み取り状態を遷移元として指定できる。
		transition.Transition = { output, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
			D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS };
		commandList->ResourceBarrier(1, &transition);

		// 入力と出力を計算シェーダーに設定し、粒子数に応じて実行する。
		Service::Render::SetCSPSO(commandList, CSPipelineType::Particle);
		commandList->SetComputeRoot32BitConstants(0, sizeof(ParticleStepConstants) / sizeof(uint32_t), &step.constants, 0);
		commandList->SetComputeRootShaderResourceView(1, particleBuffers_[readBuffer_]->GetGPUVirtualAddress());
		commandList->SetComputeRootShaderResourceView(2, upload->GetGPUVirtualAddress());
		commandList->SetComputeRootShaderResourceView(3, upload->GetGPUVirtualAddress() + spawnOffset_);
		commandList->SetComputeRootUnorderedAccessView(4, output->GetGPUVirtualAddress());
		commandList->SetComputeRootShaderResourceView(5, upload->GetGPUVirtualAddress() + programOffset_);
		commandList->Dispatch((step.constants.count + 63u) / 64u, 1, 1);

		// 更新済みのバッファを読み取り状態に戻し、次の参照先にする。
		std::swap(transition.Transition.StateBefore, transition.Transition.StateAfter);
		commandList->ResourceBarrier(1, &transition);
		readBuffer_ = writeBuffer;
	}

	///-------------------------------------------///
	/// 描画に使うマテリアルと最新の粒子バッファを設定する
	///-------------------------------------------///
	void ParticleCommon::Bind(ID3D12GraphicsCommandList* commandList) {
		commandList->SetGraphicsRootConstantBufferView(0, material_->GetBuffer()->GetGPUVirtualAddress());
		commandList->SetGraphicsRootShaderResourceView(1, particleBuffers_[readBuffer_]->GetGPUVirtualAddress());
	}
}
