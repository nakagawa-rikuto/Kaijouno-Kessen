///===Include===///
// 対応するヘッダー
#include "IndexBuffer2D.h"
// C++
#include <cassert>

namespace MiiEngine {
	///-------------------------------------------///
	/// Getter
	///-------------------------------------------///
	ID3D12Resource* IndexBuffer2D::GetBuffer() { return buffer_.Get(); }

	///-------------------------------------------///
	/// データの取得
	///-------------------------------------------///
	uint32_t* IndexBuffer2D::GetData() { return data_; }

	///-------------------------------------------///
	/// デストラクタ
	///-------------------------------------------///
	IndexBuffer2D::~IndexBuffer2D() { buffer_.Reset(); }

	///-------------------------------------------///
	///リソースの作成
	///-------------------------------------------///
	void IndexBuffer2D::Create(ID3D12Device* device, size_t sizeInBytes) {
		buffer_ = CreateBufferResourceComPtr(device, sizeInBytes);
	}
}
