#pragma once
///===Include===///
// エンジン
#include "Engine/Camera/NormalCamera.h"
#include "Engine/Camera/FollowCamera.h"
#include "Engine/DataInfo/LevelData.h"
#include "Engine/DataInfo/BlendModeData.h"
// C++
#include <vector>
#include <memory>

namespace MiiEngine {
	/// ===前方宣言=== ///
	class SceneManager;

	///=====================================================///
	/// シーンの基底クラス
	///=====================================================///
	class IScene {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		IScene() = default;

		/// <summary>
		/// デストラクタ
		/// </summary>
		virtual ~IScene();

		/// <summary>
		/// 初期化
		/// </summary>
		virtual void Initialize();

		/// <summary>
		/// フレームごとの更新処理を行う。
		/// </summary>
		virtual void Update() = 0;

		/// <summary>
		/// シーンを描画する。
		/// </summary>
		virtual void Draw() = 0;

	public: ///===Setter===///
		// SceneManager
		void SetSceneManager(SceneManager* sceneManager);

	protected: ///===メンバ変数===///

		// シーンマネージャ
		SceneManager* sceneManager_ = nullptr;
		// Camera
		std::unique_ptr<NormalCamera> defaultCamera_;
	};
}

