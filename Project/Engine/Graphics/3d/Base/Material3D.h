#pragma once
///===Include===///
/// ===include=== ///
// Engine
#include "Engine/DataInfo/FunctionData.h"

namespace MiiEngine {
	///=====================================================///
	/// マテリアル3D
	///=====================================================///
	class Material3D {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		Material3D() = default;

		/// <summary>
		/// デストラクタ
		/// </summary>
		~Material3D();

		/// <summary>
		///　リソースの生成
		/// </summary>
		void Create(ID3D12Device* device, size_t sizeInBytes);

		/// <summary>
		/// マテリアルデータの書き込み
		/// </summary>
		/// <param name="material"></param>
		void WriteData(MaterialData3D* material);

	public: ///===Getter===///
		// リソースの取得
		ID3D12Resource* GetBuffer();

	private: ///===メンバ変数===///
		// リソース
		ComPtr<ID3D12Resource> buffer_;

		// データ
		MaterialData3D* data_;
	};
}

