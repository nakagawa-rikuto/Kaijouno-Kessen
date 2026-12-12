#pragma once
///===Include===///
// PipelineType
#include "Engine/DataInfo/PipelineStateObjectType.h"
// directX
#include <d3d12.h>
// C++ 標準ライブラリ
#include <unordered_map>

namespace MiiEngine {
	///=====================================================///
	/// DepthStencil
	///=====================================================///
	class DepthStencil {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		DepthStencil() = default;

		/// <summary>
		/// デストラクタ。
		/// </summary>
		~DepthStencil() = default;

		/// <summary>
		/// デプスステンシルの生成処理
		/// </summary>
		/// <param name="Type">作成するパイプラインの種類を指定する PipelineType 型の値。</param>
		void Create(PipelineType Type);

	public: ///===Getter===///
		// デプスステンシルの取得
		D3D12_DEPTH_STENCIL_DESC GetDepthStencilDesc() const;

	private: ///===メンバ変数===///

		D3D12_DEPTH_STENCIL_DESC depthStencilDesc_{}; // DepthStencil
	};
}