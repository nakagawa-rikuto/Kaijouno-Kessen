#pragma once
///===Include===///
// 外部ライブラリ・Windows SDK
#include <d3dx12.h>

namespace MiiEngine {
	///-------------------------------------------///
	/// SceneView
	///-------------------------------------------///
	class SceneView {
	public:
		/// <summary>
		/// 描画処理
		/// </summary>
		void Draw();

	public: ///===Setter===///
		// テクスチャの設定
		void SetTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE handle);

	private: ///===メンバ変数===///
		D3D12_GPU_DESCRIPTOR_HANDLE textureHandle_{};
	};
}

