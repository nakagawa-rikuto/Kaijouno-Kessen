#pragma once
///===Include===///
// ゲーム
#include "application/Drawing/2d/Object2d.h"
// C++ 標準ライブラリ
#include <memory>
#include <vector>

/// ===前方宣言=== ///
namespace MiiEngine{
	class FollowCamera;
}

///-------------------------------------------///
/// GameOverAnimation
///-------------------------------------------///
class GameOverAnimation {
public:
	/// <summary>
	/// コンストラクタ。
	/// </summary>
	GameOverAnimation() = default;

	/// <summary>
	/// デストラクタ。
	/// </summary>
	~GameOverAnimation() = default;

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="camera">初期化する GameCamera オブジェクトへのポインタ。</param>
	void Initialize(MiiEngine::FollowCamera* camera);

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw();

	/// <summary>
	/// リセット処理
	/// </summary>
	void Reset();

public: ///===Getter===///
	// アニメーション完了フラグの取得
	bool IsCompleted() const { return isCompleted_; }

private: ///===メンバ変数===///
	/// ===ポインタ=== ///
	MiiEngine::FollowCamera* camera_ = nullptr;  // カメラ

	/// ===Sprite=== ///
	std::unique_ptr<Object2d> gameOverSprite_;  // ゲームオーバースプライト
	std::unique_ptr<Object2d> blackSprite_;     // ブラックアウト用スプライト
	std::vector<std::unique_ptr<Object2d>> customSprites_;

	/// ===アニメーション制御=== ///
	bool isCompleted_ = false;
	float phaseTimer_ = 0.0f;        // フェーズ内のタイマー

	/// ===スプライト制御=== ///
	float spriteAlpha_ = 0.0f;       // スプライトの透明度
	float blackAlpha_ = 0.0f;        // ブラックアウトの透明度
	Vector2 shakeOffset_ = { 0.0f, 0.0f };      // シェイクのオフセット
	Vector2 originalSpritePos_ = { 0.0f, 0.0f }; // スプライトの元の位置
	Vector4 resultColor_{};
	Vector4 blackoutColor_{};

	/// ===カメラ制御=== ///
	Vector3 initialCameraOffset_ = { 0.0f, 0.5f, -20.0f }; // カメラの初期Orbitingオフセット

	/// ===フェーズ管理=== ///
	enum class Phase {
		AooroachCamera, // カメラを近づける
		DrawSprite,    // スプライトを表示する
		ShakeSprite    // スプライトをシェイクさせる
	};
	Phase phase_ = Phase::AooroachCamera;

private: ///===メンバ関数===///

	/// <summary>
	/// ApproachCameraフェーズの更新処理
	/// </summary>
	void UpdateApproachCamera();

	/// <summary>
	/// DrawSpriteフェーズの更新処理
	/// </summary>
	void UpdateDrawSprite();

	/// <summary>
	/// ShakeSpriteフェーズの更新処理
	/// </summary>
	void UpdateShakeSprite();
};
