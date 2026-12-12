///===Include===///
// 対応するヘッダー
#include "BufferBase.h"
// C++
#include <cassert>

namespace MiiEngine {
	///-------------------------------------------///
	/// Setter
	///-------------------------------------------///
	void BufferBase::SetBuffer(ID3D12Resource* buffer) { buffer_ = buffer; }

	///-------------------------------------------///
	/// Getter
	///-------------------------------------------///
	ID3D12Resource* BufferBase::GetBuffer() { return buffer_.Get(); }

	///-------------------------------------------///
	/// デストラクタ
	///-------------------------------------------///
	BufferBase::~BufferBase() { buffer_.Reset(); }

	///-------------------------------------------///
	/// リソースの生成
	///-------------------------------------------///
	void BufferBase::Create(ID3D12Device* device, size_t sizeInBytes, DXGI_FORMAT format, D3D12_RESOURCE_FLAGS flags, D3D12_HEAP_TYPE heapType) {
		buffer_ = CreateBufferResourceComPtr(device, sizeInBytes, format, flags, heapType);
	}
}