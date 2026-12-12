#pragma once
///===Include===///
/// ===include=== ///
#include "Engine/DataInfo/FunctionData.h"

namespace MiiEngine {
	///=====================================================///
	/// Light
	///=====================================================///
	class BufferBase {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		BufferBase() = default;

		/// <summary>
		/// デストラクタ
		/// </summary>
		~BufferBase();

		/// <summary>
		/// バイト単位で指定したサイズのリソースの生成処理
		/// </summary>
		/// <param name="device">リソースの作成に使用する ID3D12Device へのポインタ。</param>
		/// <param name="sizeInBytes">作成するリソースのサイズ（バイト単位）。</param>
		void Create(
			ID3D12Device* device, 
			size_t sizeInBytes, 
			DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN, 
			D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE, 
			D3D12_HEAP_TYPE heapType = D3D12_HEAP_TYPE_UPLOAD);

	public: ///===Setter===///
		// バッファリソースの設定
		void SetBuffer(ID3D12Resource* buffer);

	public: ///===Getter===///
		// バッファリソースの取得
		ID3D12Resource* GetBuffer();

	private: ///===メンバ変数===///

		ComPtr<ID3D12Resource> buffer_;
	};
}
