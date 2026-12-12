#pragma once
///===Include===///
// エンジン
#include "Engine/DataInfo/FunctionData.h"

namespace MiiEngine {
	///=====================================================///
	/// Transform2D
	///=====================================================///
	class Transform2D {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		Transform2D() = default;

		/// <summary>
		/// デストラクタ
		/// </summary>
		~Transform2D();

		/// <summary>
		/// Resourceの生成
		/// </summary>
		void Create(ID3D12Device* device, size_t sizeInBytes);

		/// <summary>
		/// データの書き込み
		/// </summary>
		/// <param name="transform"></param>
		void WriteData(TransformationMatrix2D* data);

	public: ///===Setter===///
		// データのセット
		void SetData(TransformationMatrix2D* data);

	public: ///===Getter===///
		// リソースの取得
		ID3D12Resource* GetBuffer();
		// データの取得
		TransformationMatrix2D* GetData();

	private: ///===メンバ変数===///

		ComPtr<ID3D12Resource> buffer_;

		TransformationMatrix2D* data_;
	};
}

