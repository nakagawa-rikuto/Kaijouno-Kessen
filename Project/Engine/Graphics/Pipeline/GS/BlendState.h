#pragma once
///===Include===///
// PipelineType
#include "Engine/DataInfo/PipelineStateObjectType.h"
// c++
#include <d3d12.h>

namespace MiiEngine {
	///=====================================================///
	/// BlendState
	///=====================================================///
	class BlendState {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		BlendState() = default;

		/// <summary>
		/// デストラクタ。
		/// </summary>
		~BlendState() = default;

		/// <summary>
		///  ブレンドステートの生成
		/// </summary>
		/// <param name="mode">使用するブレンド（合成）モード。BlendMode 列挙型の値を指定します。</param>
		void Create(BlendMode mode);

	public: ///===Getter===///
		// ブレンドステートの取得
		D3D12_BLEND_DESC GetBlendDesc();

	private: ///===メンバ変数===///

		D3D12_BLEND_DESC blendDesc_{}; // BlendState
	};
}
