#pragma once
///===Include===///
// エンジン
#include "Engine/Core/ComPtr.h"
// Type
#include "Engine/DataInfo/PipelineStateObjectType.h"
// c++
#include <d3d12.h>
// C++ 標準ライブラリ
#include <unordered_map>
#include <functional>

namespace MiiEngine {
	/// ===前方宣言=== ///
	class DXCommon;

	///=====================================================///
	/// ComputeShader用RootSignature
	///=====================================================///
	class CSRootSignature {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		CSRootSignature() = default;

		/// <summary>
		/// デストラクタ
		/// </summary>
		~CSRootSignature();

		/// <summary>
		/// ルートシグネイチャの生成処理
		/// </summary>
		/// <param name="dxCommon">DXCommon インスタンスへのポインタ。デバイスやコマンドキューなどの共通 DirectX リソースとコンテキストを提供します。</param>
		/// <param name="Type">作成するパイプラインの種類を指定する CSPipelineType 値（例: グラフィックス、コンピュート）。</param>
		void Create(DXCommon* dxCommon, CSPipelineType Type);

	public: ///===Getter===///
		// ルートシグネイチャの取得
		ID3D12RootSignature* GetRootSignature()const;

	private: ///===メンバ変数===///

		ComPtr<ID3D12RootSignature> rootSignature_; // ルートシグネイチャ
	};
}

