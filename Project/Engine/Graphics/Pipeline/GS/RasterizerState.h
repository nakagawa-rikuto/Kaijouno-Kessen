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
	/// RasterizerState
	///=====================================================///
	class RasterizerState {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		RasterizerState() = default;

		/// <summary>
		/// デストラクタ。
		/// </summary>
		~RasterizerState() = default;

		/// <summary>
		/// ラスタライザステートの生成処理
		/// </summary>
		/// <param name="Type">作成するパイプラインの種類を指定します。</param>
		void Create(PipelineType Type);

	public: ///===Getter===///
		// ラスタライザステートの取得
		D3D12_RASTERIZER_DESC GetRasterizerState()const;

	private: ///===メンバ変数===///
		// RasterizerState
		D3D12_RASTERIZER_DESC rasterizerDesc_{};
	};
}
