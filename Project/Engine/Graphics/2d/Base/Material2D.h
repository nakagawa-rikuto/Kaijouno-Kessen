#pragma once
///===Include===///
/// ===include=== ///
#include "Engine/DataInfo/FunctionData.h"

namespace MiiEngine {
	///=====================================================///
	/// Material2D
	///=====================================================///
	class Material2D {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		Material2D() = default;

		/// <summary>
		/// デストラクタ
		/// </summary>
		~Material2D();

		/// <summary>
		///　リソースの生成
		/// </summary>
		void Create(ID3D12Device* device, size_t sizeInBytes);

	public: ///===Getter===///
		// リソースの取得
		ID3D12Resource* GetBuffer();
		// データの取得
		MaterialData2D* GetData();

	private: ///===メンバ変数===///
		// リソース

		ComPtr<ID3D12Resource> buffer_;

		// データ
		MaterialData2D* data_;
	};
}

