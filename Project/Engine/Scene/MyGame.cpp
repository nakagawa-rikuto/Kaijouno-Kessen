///===Include===///
// 対応するヘッダー
#include "MyGame.h"
// シーンファクトリー
#include "Engine/Scene/SceneFactory.h"
// Service
#include "Service/Loader.h"
#include "Service/Particle.h"
// Logger
#include "Engine/Core/Logger.h"
// c++
#include <chrono>
#include <future>
#include <stdexcept>
#include <objbase.h>

/// === COM初期化 === ///
namespace {
	class LoadingThreadCom {
	public:
		///-------------------------------------------///
		/// コンストラクタ。
		///-------------------------------------------///
		LoadingThreadCom() {
			const HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
			if (FAILED(result)) {
				throw std::runtime_error("COM initialization failed on a loading thread (HRESULT " + std::to_string(result) + ")");
			}
		}

		///-------------------------------------------///
		/// デストラクタ。
		///-------------------------------------------///
		~LoadingThreadCom() { CoUninitialize(); }

		///-------------------------------------------///
		/// コンストラクタ。
		///-------------------------------------------///
		LoadingThreadCom(const LoadingThreadCom&) = delete;
		LoadingThreadCom& operator=(const LoadingThreadCom&) = delete;
	};
}

using namespace Service;
namespace MiiEngine {
	///-------------------------------------------///
	/// コンストラクタ、デストラクタ
	///-------------------------------------------///
	MyGame::MyGame() = default;
	///-------------------------------------------///
	/// デストラクタ。
	///-------------------------------------------///
	MyGame::~MyGame() {
		sceneFactory_.reset();
		sceneManager_.reset();
	}

	///-------------------------------------------///
	/// 初期化
	///-------------------------------------------///
	void MyGame::Initialize(const wchar_t* title) {
		// 基底クラスの初期化
		Framework::Initialize(title);

		/// ===読み込み処理=== ///
		const auto loadStart = std::chrono::steady_clock::now();
		LoadEngineResource();

		auto jsonLoad = std::async(std::launch::async, [this] {
			LoadJson();
		});
		auto audioLoad = std::async(std::launch::async, [this] {
			const LoadingThreadCom com;
			LoadAudio();
		});
		auto graphicsLoad = std::async(std::launch::async, [this] {
			const LoadingThreadCom com;
			LoadTexture();
			LoadModel();
			LoadAnimation();
		});

		jsonLoad.get();
		audioLoad.get();
		graphicsLoad.get();

		// ===読み込み時間の計測=== ///
		const auto totalTime = std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::steady_clock::now() - loadStart);
		Log("[StartupLoad] total=" + std::to_string(totalTime.count()) + " ms\n");

		/// ===シーンの作成=== ///
		// シーンファクトリーの生成
		sceneFactory_ = std::make_unique<SceneFactory>();

		// シーンマネージャの初期化
		sceneManager_ = std::make_unique<SceneManager>();
		sceneManager_->Initialize(sceneFactory_.get(), spriteManager_.get());

		// スタートシーンの設定
#ifdef _DEBUG
		sceneManager_->ChangeScene(SceneType::Game);
#else
		sceneManager_->ChangeScene(SceneType::Title);
#endif
	}

	///-------------------------------------------///
	/// 終了処理
	///-------------------------------------------///
	void MyGame::Finalize() {
		// シーンの解放処理
		sceneManager_.reset();
		sceneFactory_.reset();

		// 基底クラスの終了処理
		Framework::Finalize();
	}

	///-------------------------------------------///
	/// 更新
	///-------------------------------------------///
	void MyGame::Update() {
		// シーンの更新
		sceneManager_->Update();

		// Frameworkの更新
		Framework::Update();
	}

	///-------------------------------------------///
	/// 描画
	///-------------------------------------------///
	void MyGame::Draw() {
		// 描画前処理
		Framework::PreDraw();

		// シーンの描画
		sceneManager_->Draw();

		// 描画後処理
		Framework::PostDraw();
	}


	///-------------------------------------------///
	/// エンジン用のリソースを読み込む
	///-------------------------------------------///
	void MyGame::LoadEngineResource() {
		/// ===Texture=== ///
		Loader::LoadTexture("uvChecker", "uvChecker.png");
		Loader::LoadTexture("monsterBall", "monsterBall.png");
		Loader::LoadTexture("White", "WhiteTexture.png");

		// Particle
		Loader::LoadTexture("Particle", "Particle/Particle.png");
		Loader::LoadTexture("circle", "Particle/circle.png");
		Loader::LoadTexture("circle2", "Particle/circle2.png");
		Loader::LoadTexture("gradationLine", "Particle/gradationLine.png");
		Loader::LoadTexture("MovementBoundary", "Particle/MovementBoundary.png");
		Loader::LoadTexture("Spark", "Particle/Spark.png");
		Loader::LoadTexture("FlameEye", "Particle/FlameEye.png");
		Loader::LoadTexture("Fire", "Particle/Fire.png");
		Loader::LoadTexture("Cloud", "Particle/Cloud.png");
		Loader::LoadTexture("Corona", "Particle/Corona.png");
		Loader::LoadTexture("Smoke", "Particle/Smoke.png");
		Loader::LoadTexture("Solar", "Particle/Solar.png");
		Loader::LoadTexture("Flame", "Particle/Flame.png");

		// OffScreen
		Loader::LoadTexture("noise0", "OffScreen/noise0.png");
		Loader::LoadTexture("noise1", "OffScreen/noise1.png");

		// DDS
		Loader::LoadTexture("skyBox", "DDS/rostock_laage_airport_4k.dds");

		/// ===Model=== ///
		Loader::LoadModel("plane", "Particle/Plane/ParticlePlane.gltf");					// Particle用の平面モデル
		Loader::LoadModel("sphere", "Particle/Sphere/ParticleSphere.gltf");					// Particle用の球体モデル
		Loader::LoadModel("cube", "Particle/Cube/ParticleCube.gltf");						// Particle用の立方体モデル
		Loader::LoadModel("triangle", "Particle/Triangle/ParticleTriangle.gltf");			// Particle用の三角形モデル

#ifdef _DEBUG
		// Animation
		Loader::LoadAnimation("simpleSkin", "simpleSkin/simpleSkin.gltf");
		Loader::LoadAnimation("human", "human/sneakWalk.gltf");
#endif // _DEBUG
	}

	///-------------------------------------------///
	/// Soundの読み込み関数
	///-------------------------------------------///
	void MyGame::LoadAudio() {
		// 各シーンやゲーム中で使う音源を読み込む。
		Loader::LoadWave("title", "title.wav");
		Loader::LoadWave("game", "game.wav");

		for (const char* effect : {
			"UiSelect", "UiConfirm", "OptionOpen", "VolumeUp", "VolumeDown", "TitleTransition",
			"PlayerWaterStep", "PlayerSlash", "PlayerBeam", "BossAirMove", "BossWaterMove",
			"BossDive", "BossDownward", "BossJumpSmash", "BossRotate", "BossMissileLaunch",
			"BossMissileSplash", "BossPhaseWarning", "BossPhaseExplosion", "BossOrbitingOrbs",
			"BossParabolicShot", "GameClear", "PlayerDeath", "PlayerHit", "BossHit",
			"WeaponSwitchMelee", "WeaponSwitchRanged"
		}) {
			Loader::LoadSoundEffect(effect);
		}
	}

	///-------------------------------------------///
	///	テクスチャの読み込み処理
	///-------------------------------------------///
	void MyGame::LoadTexture() {
		/// ===Game=== ///
		// SceneTransition
		Loader::LoadTexture("ShatterGlass", "Animation/SceneTransitionSpirte.png");

		// TitleUI
		Loader::LoadTexture("TitleBG", "TitleUI/SkyBG.png");
		Loader::LoadTexture("TitleBGKiri", "TitleUI/BGsecond.png");
		Loader::LoadTexture("Title", "TitleUI/Title.png");
		Loader::LoadTexture("Start", "TitleUI/Start.png");
		Loader::LoadTexture("Option", "TitleUI/Option.png");
		Loader::LoadTexture("Exit", "TitleUI/Exit.png");
		Loader::LoadTexture("OverLay", "TitleUI/OverLay.png");

		// GameUI
		Loader::LoadTexture("MoveUI", "GameUI/MoveUI.png");
		Loader::LoadTexture("LockOnUI", "GameUI/LockOnUI.png");
		Loader::LoadTexture("CameraUI", "GameUI/CameraUi.png");
		Loader::LoadTexture("AttackUI", "GameUI/AttackUI.png");
		Loader::LoadTexture("BeamUI", "GameUI/BeamUI.png");
		Loader::LoadTexture("DodgeUI", "GameUI/DodgeUI.png");
		Loader::LoadTexture("xButton", "GameUI/xbox_button_color_x.png");
		Loader::LoadTexture("aButton", "GameUI/xbox_button_color_a.png");
		Loader::LoadTexture("leftStick", "GameUI/xbox_stick_l.png");
		Loader::LoadTexture("rightStick", "GameUI/xbox_stick_r.png");
		Loader::LoadTexture("rightStickPush", "GameUI/xbox_stick_side_r.png");
		Loader::LoadTexture("menuButton", "GameUI/xbox_button_menu.png");
		Loader::LoadTexture("dKey", "GameUI/keyboard_d.png");
		Loader::LoadTexture("sKey", "GameUI/keyboard_s.png");
		Loader::LoadTexture("wKey", "GameUI/keyboard_w.png");
		Loader::LoadTexture("aKey", "GameUI/keyboard_a.png");
		Loader::LoadTexture("qKey", "GameUI/keyboard_q.png");
		Loader::LoadTexture("spaceKey", "GameUI/keyboard_space.png");
		Loader::LoadTexture("escapeKey", "GameUI/keyboard_escape.png");
		Loader::LoadTexture("leftMouseButton", "GameUI/mouse_left.png");
		Loader::LoadTexture("scrollWheel", "GameUI/mouse_scroll_vertical.png");
		Loader::LoadTexture("mouseHorizontal", "GameUI/mouse_horizontal.png");
		Loader::LoadTexture("RBButton", "GameUI/xbox_rb.png");
		Loader::LoadTexture("HudPlayer", "GameUI/HudPlayer.png");
		Loader::LoadTexture("HudBoss", "GameUI/HudBoss.png");
		Loader::LoadTexture("HudOptions", "GameUI/HudOptions.png");

		// OptionUI
		Loader::LoadTexture("OptionTitle", "OptionUI/OptionTitle.png");
		Loader::LoadTexture("OptionVolume", "OptionUI/Volume.png");
		Loader::LoadTexture("OptionClose", "OptionUI/Close.png");

		// GameAnimation
		Loader::LoadTexture("GameOverAnimation", "Animation/GameOverAnimation.png");
	}

	///-------------------------------------------///
	/// モデルの読み込み処理
	///-------------------------------------------///w
	void MyGame::LoadModel() {
		/// ===Entity=== ///
		Loader::LoadModel("PlayerWeapon", "Entity/Player/PlayerWeapon/PlayerWeapon.gltf");	// プレイヤー武器
		Loader::LoadModel("CloseEnemy", "Entity/Enemy/CloseEnemy/CloseEnemy.gltf");			// 近距離敵
		Loader::LoadModel("BossWeapon", "Entity/Enemy/Boss/Weapon/BossWeapon.gltf");		// ボス武器

		/// ===Object=== ///
		Loader::LoadModel("RockSebed", "Object/Ground/RockSebed.gltf");						// 地面
		Loader::LoadModel("Object", "Object/Wall/BossStageWall.gltf");						// 壁
		Loader::LoadModel("sky", "Object/Sky/sky.gltf");									// sky
	}

	///-------------------------------------------///
	/// アニメーションモデルの読み込み処理
	///-------------------------------------------///
	void MyGame::LoadAnimation() {
		/// ===Player=== ///
		Loader::LoadAnimation("AnimationPlayer", "Player/Player.gltf");
	}

	///-------------------------------------------///
	/// Jsonデータの読み込み処理
	///-------------------------------------------///
	void MyGame::LoadJson() {
		/// ===Game=== ///
		Loader::LoadLevelJson("Level/stage.json");
	}
} 
