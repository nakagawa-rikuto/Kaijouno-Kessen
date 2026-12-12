#pragma once
///===Include===///
// エンジン
#include "Engine/DataInfo/FunctionData.h"

namespace MiiEngine {
	///=====================================================///
	/// VertexBuffer2D
	///=====================================================///
	class VertexBuffer2D {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		VertexBuffer2D() = default;

		/// <summary>
		/// デストラクタ
		/// </summary>
		~VertexBuffer2D();

		/// <summary>
		/// Resourceの生成
		/// </summary>
		/// <param name="device"></param>
		/// <param name="sizeInBytes"></param>
		void Create(ID3D12Device* device, size_t sizeInBytes);

		/// <summary>
		/// データの書き込み
		/// </summary>
		/// <param name="transform"></param>
		void WriteData(VertexData2D* data);

	public: ///===Setter===///
		// データのセット
		void SetData(VertexData2D* data);

	public: ///===Getter===///
		// リソースの取得
		ID3D12Resource* GetBuffer();
		// データの取得
		VertexData2D* GetData();

	private: ///===メンバ変数===///

		ComPtr<ID3D12Resource> buffer_;

		VertexData2D* data_;
	};
}

