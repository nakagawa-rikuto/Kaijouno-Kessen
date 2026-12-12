#pragma once
///===Include===///
// エンジン
#include "Engine/DataInfo/FunctionData.h"

namespace MiiEngine {
	///=====================================================///
	/// Transform3D
	///=====================================================///
	class Transform3D {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		Transform3D() = default;

		/// <summary>
		/// デストラクタ
		/// </summary>
		~Transform3D();

		/// <summary>
		/// Resourceの生成
		/// </summary>
		void Create(ID3D12Device* device, size_t sizeInBytes);

	public: ///===Getter===///
		// リソースの取得
		ID3D12Resource* GetBuffer();
		// データの取得
		TransformationMatrix3D* GetData();

	private: ///===メンバ変数===///

		ComPtr<ID3D12Resource> buffer_;

		TransformationMatrix3D* data_;
	};
}
