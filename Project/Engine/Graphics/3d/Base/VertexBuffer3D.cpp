///===Include===///
// 対応するヘッダー
#include "VertexBuffer3D.h"

// C++ 標準ライブラリ
#include <cassert>

namespace MiiEngine {
	///-------------------------------------------///
	/// Getter
	///-------------------------------------------///
	ID3D12Resource* VertexBuffer3D::GetBuffer() { return buffer_.Get(); }

	///-------------------------------------------///
	/// データの取得
	///-------------------------------------------///
	VertexData3D* VertexBuffer3D::GetData() { return data_; }

	///-------------------------------------------///
	/// デストラクタ
	///-------------------------------------------///
	VertexBuffer3D::~VertexBuffer3D() { buffer_.Reset(); }

	///-------------------------------------------///
	/// リソースの生成
	///-------------------------------------------///
	void VertexBuffer3D::Create(ID3D12Device* device, size_t sizeInBytes) {
		buffer_ = CreateBufferResourceComPtr(device, sizeInBytes);
	}
}