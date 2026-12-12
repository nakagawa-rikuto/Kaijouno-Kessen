#pragma once
///===Include===///
// エンジン
#include "Engine/DataInfo/FunctionData.h"

namespace MiiEngine {
	///=====================================================///
	/// VertexBuffer3D
	///=====================================================///
	class VertexBuffer3D {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		VertexBuffer3D() = default;

		/// <summary>
		/// デストラクタ
		/// </summary>
		~VertexBuffer3D();

		// Resourceの生成
		// <param name="device">リソースを作成するための ID3D12Device オブジェクトへのポインター。</param>
		// <param name="sizeInBytes">作成するリソースのサイズ (バイト単位)。</param>
		void Create(ID3D12Device* device, size_t sizeInBytes);

	public: ///===Getter===///
		// リソースの取得
		ID3D12Resource* GetBuffer();
		// データの取得
		VertexData3D* GetData();

	private: ///===メンバ変数===///

		ComPtr<ID3D12Resource> buffer_;

		VertexData3D* data_;
	};
}

