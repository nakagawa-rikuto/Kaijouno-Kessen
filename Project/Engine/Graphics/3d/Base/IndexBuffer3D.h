#pragma once
///===Include===///
// エンジン
#include "Engine/DataInfo/FunctionData.h"

namespace MiiEngine {
	///=====================================================///
	/// IndexBuffer3D
	///=====================================================///
	class IndexBuffer3D {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		IndexBuffer3D() = default;

		/// <summary>
		/// デストラクタ
		/// </summary>
		~IndexBuffer3D();

		/// <summary>
		/// Resourceの生成
		/// </summary>
		/// <param name="device"></param>
		/// <param name="sizeInBytes"></param>
		void Create(ID3D12Device* device, size_t sizeInBytes);

	public: ///===Getter===///
		// リソースの取得
		ID3D12Resource* GetBuffer();
		// データの取得
		uint32_t* GetData();

	private: ///===メンバ変数===///

		ComPtr<ID3D12Resource> buffer_;

		uint32_t* data_;
	};
}

