///===Include===///
// 対応するヘッダー
#include "UAV.h"

namespace MiiEngine {
	///-------------------------------------------///
	/// Getter
	///-------------------------------------------///
	D3D12_UNORDERED_ACCESS_VIEW_DESC UAV::GetUAVDesc() const { return desc_; }

	///-------------------------------------------///
	/// 内部で保持している ID3D12Resource の生ポインタを取得します。
	///-------------------------------------------///
	ID3D12Resource* UAV::GetResource() const { return resource_; }

	///-------------------------------------------///
	/// UAVの生成処理
	///-------------------------------------------///
	void UAV::Create(ID3D12Device* device, ID3D12Resource* targetResource, UINT numElements, UINT structureByteStride, D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle) {

		// リソースを保存
		resource_ = targetResource;

		// デスクの設定
		desc_.Format = DXGI_FORMAT_UNKNOWN;
		desc_.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
		desc_.Buffer.FirstElement = 0;
		desc_.Buffer.NumElements = numElements;
		desc_.Buffer.CounterOffsetInBytes = 0;
		desc_.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_NONE;
		desc_.Buffer.StructureByteStride = structureByteStride;

		device->CreateUnorderedAccessView(resource_, nullptr, &desc_, cpuHandle);
	}

	///-------------------------------------------///
	/// 2DテクスチャとしてUAVを生成する処理
	///-------------------------------------------///
	void UAV::CreateAsTexture2D(ID3D12Device* device, ID3D12Resource* targetResource, DXGI_FORMAT format, D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle) {
		// リソースを保存
		resource_ = targetResource;

		// デスクの設定
		desc_.Format = format;
		desc_.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
		desc_.Texture2D.MipSlice = 0;
		desc_.Texture2D.PlaneSlice = 0;

		// UAVの作成
		device->CreateUnorderedAccessView(resource_, nullptr, &desc_, cpuHandle);
	}
}