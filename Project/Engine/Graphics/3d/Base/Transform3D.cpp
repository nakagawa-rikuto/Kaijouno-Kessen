///===Include===///
// 対応するヘッダー
#include "Transform3D.h"

// C++ 標準ライブラリ
#include <cassert>

namespace MiiEngine {
	///-------------------------------------------///
	/// Getter
	///-------------------------------------------///
	ID3D12Resource* Transform3D::GetBuffer() { return buffer_.Get(); }

	///-------------------------------------------///
	/// データの取得
	///-------------------------------------------///
	TransformationMatrix3D* Transform3D::GetData() { return data_; }

	///-------------------------------------------///
	/// デストラクタ
	///-------------------------------------------///
	Transform3D::~Transform3D() { buffer_.Reset(); }

	///-------------------------------------------///
	///
	///-------------------------------------------///
	void Transform3D::Create(ID3D12Device* device, size_t sizeInBytes) {
		buffer_ = CreateBufferResourceComPtr(device, sizeInBytes);
	}
}