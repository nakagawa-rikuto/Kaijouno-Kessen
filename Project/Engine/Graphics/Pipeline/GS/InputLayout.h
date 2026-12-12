#pragma once
///===Include===///
// PipelineType
#include "Engine/DataInfo/PipelineStateObjectType.h"
// c++
#include <d3d12.h>
// C++ 標準ライブラリ
#include <unordered_map>

namespace MiiEngine {
	///=====================================================///
	/// InputLayout
	///=====================================================///
	class InputLayout {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		InputLayout() = default;

		/// <summary>
		/// デストラクタ。
		/// </summary>
		~InputLayout() = default;

		/// <summary>
		/// インプットレイアウトの生成処理
		/// </summary>
		/// <param name="Type">作成するパイプラインの種類を指定します。</param>
		void Create(PipelineType Type);

	public: ///===Getter===///
		// インプットレイアウトの取得
		D3D12_INPUT_LAYOUT_DESC GetInputLayout()const;

	private: ///===メンバ変数===///

		D3D12_INPUT_LAYOUT_DESC inputLayoutDesc_{}; // InputLayout
	};
}
