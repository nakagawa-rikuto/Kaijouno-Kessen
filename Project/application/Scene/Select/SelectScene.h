#pragma once
///===Include===///
// IScene
#include "Engine/Scene/IScene.h"

// OceanGround
#include <application/Game/Object/GameGround/GroundOcean.h>
// ゲーム
#include "application/Game/Object/GameGround/OceanBuoyancy.h"
// C++ 標準ライブラリ
#include <cstddef>
#include <deque>

///=====================================================///
/// セレクトシーン
///=====================================================///
class SelectScene : public MiiEngine::IScene {
public:/// ===メンバ関数=== ///

	/// <summary>
	/// コンストラクタ。
	/// </summary>
	SelectScene() = default;
	/// <summary>
	/// デストラクタ
	/// </summary>
	~SelectScene();

	/// <summary>
	/// 初期化処理
	/// </summary>
	void Initialize() override;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update() override;

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw() override;

private: ///===メンバ変数===///
	// 選択シーンのカメラ投影設定
	static constexpr float kCameraFieldOfView = 0.75f;
#ifdef USE_IMGUI
	static constexpr float kPreviewNearClip = 0.1f;
	static constexpr float kSurfacePreviewNearClip = 2.5f;
#endif

	/// <summary>
	/// シーン用
	/// </summary>
	
	std::unique_ptr<GroundOcean> oceanGround_;
	struct FloatingBox {
		Object3d model;
		OceanBuoyancy buoyancy;
		MiiEngine::QuaternionTransform transform{};
	};
	std::deque<FloatingBox> floatingBoxes_;
	float boxDensity_ = 0.55f;

private: ///===メンバ関数===///
	/// <summary>
	/// 選択シーンに浮遊する箱を追加する。
	/// </summary>
	void AddFloatingBox();
	/// <summary>
	/// 列の配置に合わせて箱の位置と浮力の状態を初期化する。
	/// </summary>
	void ResetFloatingBox(FloatingBox& box, std::size_t index);
	/// <summary>
	/// 箱の配置範囲に合わせて海面に波を発生させる。
	/// </summary>
	void EmitWaveAcrossBoxes();
};

