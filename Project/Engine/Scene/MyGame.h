#pragma once
///===Include===///
// Engine
#include "Engine/Scene/Framework.h"
// SceneManager
#include "Engine/System/Managers/SceneManager.h"

namespace MiiEngine {
	///=====================================================///
	/// ゲーム全体
	///=====================================================///
	class MyGame : public Framework {
	public:

		/// <summary>
		/// コンストラクタ、デストラクタ
		/// </summary>
		MyGame();
		/// <summary>
		/// デストラクタ。
		/// </summary>
		~MyGame();

		/// <summary>
		/// 初期化処理
		/// </summary>
		/// <param name="title">タイトルの名前</param>
		void Initialize(const wchar_t* title) override;

		/// <summary>
		/// 終了処理
		/// </summary>
		void Finalize() override;

		/// <summary>
		/// 毎フレームの更新処理
		/// </summary>
		void Update() override;

		/// <summary>
		/// 描画処理
		/// </summary>
		void Draw() override;

	private: ///===メンバ変数===///

		/// ===シーン=== ///
		// シーンマネージャ
		std::unique_ptr<SceneManager> sceneManager_;
	private: ///===メンバ関数===///
		/// ===Load=== ///

		/// <summary>
		/// エンジン用のリソースを
		/// </summary>
		void LoadEngineResource();

		/// <summary>
		/// Audioの読み込み処理
		/// </summary>
		void LoadAudio();

		/// <summary>
		/// テクスチャの読み込み処理
		/// </summary>
		void LoadTexture();

		/// <summary>
		/// モデルの読み込み処理
		/// </summary>
		void LoadModel();

		/// <summary>
		/// アニメーションモデルの読み込み処理
		/// </summary>
		void LoadAnimation();

		/// <summary>
		/// Jsonデータの読み込み処理
		/// </summary>
		void LoadJson();
	};
}

