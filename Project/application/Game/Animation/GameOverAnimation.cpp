///===Include===///
// 対応するヘッダー
#include "GameOverAnimation.h"
// Camera
#include "Engine/Camera/FollowCamera.h"
// Service
#include "Service/Sprite.h"
// ゲーム
#include "application/Game/UI/UILayout.h"
// C++
#include <algorithm>
#include <cmath>

// 定数定義
namespace {
    // カメラアプローチフェーズ
    constexpr float CAMERA_ZOOM_SPEED = 0.05f;          // カメラのズーム速度
    constexpr float CAMERA_TARGET_DISTANCE = 7.0f;       // Orbitingカメラの目標距離

    // スプライト表示フェーズ
    constexpr float SPRITE_FADE_IN_SPEED = 0.03f;       // フェードイン速度
    constexpr float SPRITE_DISPLAY_TIME = 90.0f;        // スプライト表示時間(フレーム)

    // スプライトシェイクフェーズ
    constexpr float SHAKE_INTENSITY_START = 1.0f;       // シェイクの初期強さ
    constexpr float SHAKE_INTENSITY_MAX = 20.0f;        // シェイクの最大強さ
    constexpr float SHAKE_FREQUENCY = 1.2f;             // シェイクの周波数
    constexpr float FADE_OUT_SPEED = 0.01f;             // フェードアウト速度
    constexpr float SHAKE_DURATION = 140.0f;            // シェイク時間(フレーム)
}

///-------------------------------------------///
/// 初期化
///-------------------------------------------///
void GameOverAnimation::Initialize(MiiEngine::FollowCamera* camera) {
    camera_ = camera;

    const auto layout = UILayout::Load(UILayout::Screen::GameOver);
    const auto scale = Service::Sprite::GetBaseScale();

    gameOverSprite_ = std::make_unique<Object2d>();
    UILayout::InitializeSprite(*gameOverSprite_, UILayout::Get(layout, "result"), scale);
    resultColor_ = gameOverSprite_->GetColor();
    gameOverSprite_->SetColor({ resultColor_.x, resultColor_.y, resultColor_.z, 0.0f });
    gameOverSprite_->SetIsDraw(false);

    blackSprite_ = std::make_unique<Object2d>();
    UILayout::InitializeSprite(*blackSprite_, UILayout::Get(layout, "blackout"), scale);
    blackoutColor_ = blackSprite_->GetColor();
    blackSprite_->SetColor({ blackoutColor_.x, blackoutColor_.y, blackoutColor_.z, 0.0f });
    blackSprite_->SetIsDraw(false);
    customSprites_ = UILayout::CreateCustomSprites(layout, scale);
    for (const auto& sprite : customSprites_) {
        sprite->SetIsDraw(false);
    }

    // 状態の初期化
    phase_ = Phase::AooroachCamera;
    isCompleted_ = false;
    phaseTimer_ = 0.0f;
    spriteAlpha_ = 0.0f;
    blackAlpha_ = 0.0f;
    shakeOffset_ = { 0.0f, 0.0f };
    originalSpritePos_ = gameOverSprite_->GetPosition();

    // カメラの初期オフセットを保存
    if (camera_) {
        camera_->SetFollowCamera(MiiEngine::FollowCameraType::Orbiting);
        camera_->SetStick({ 0.0f, 0.0f });
        initialCameraOffset_ = camera_->GetOrbitingOffset();
    }
}

///-------------------------------------------///
/// 更新
///-------------------------------------------///
void GameOverAnimation::Update() {
    if (isCompleted_) {
        return;
    }

    switch (phase_) {
    case Phase::AooroachCamera:
        UpdateApproachCamera();
        break;

    case Phase::DrawSprite:
        UpdateDrawSprite();
        break;

    case Phase::ShakeSprite:
        UpdateShakeSprite();
        break;
    }

    // スプライトの更新
    if (gameOverSprite_) {
        gameOverSprite_->Update();
    }
    if (blackSprite_) {
        blackSprite_->Update();
    }
}

///-------------------------------------------///
/// 描画
///-------------------------------------------///
void GameOverAnimation::Draw() {
    // スプライト描画フェーズ以降でゲームオーバースプライトを描画
    if (phase_ == Phase::DrawSprite || phase_ == Phase::ShakeSprite) {
        if (gameOverSprite_) {
            gameOverSprite_->SetIsDraw(true);
        }
    }

    // ブラックアウトの描画

    if (phase_ == Phase::ShakeSprite && blackAlpha_ > 0.0f) {
        if (blackSprite_) {
            blackSprite_->SetIsDraw(true);
        }
    }
    for (const auto& sprite : customSprites_) {
        sprite->SetIsDraw(phase_ == Phase::DrawSprite || phase_ == Phase::ShakeSprite);
    }
}

///-------------------------------------------///
/// リセット
///-------------------------------------------///
void GameOverAnimation::Reset() {
    phase_ = Phase::AooroachCamera;
    isCompleted_ = false;
    phaseTimer_ = 0.0f;
    spriteAlpha_ = 0.0f;
    blackAlpha_ = 0.0f;
    shakeOffset_ = { 0.0f, 0.0f };

    if (gameOverSprite_) {
        gameOverSprite_->SetColor({ resultColor_.x, resultColor_.y, resultColor_.z, 0.0f });
        gameOverSprite_->SetIsDraw(false);
        gameOverSprite_->SetPosition(originalSpritePos_);
    }

    if (blackSprite_) {
        blackSprite_->SetColor({ blackoutColor_.x, blackoutColor_.y, blackoutColor_.z, 0.0f });
        blackSprite_->SetIsDraw(false);
    }

    for (const auto& sprite : customSprites_) {
        sprite->SetIsDraw(false);
    }

    // カメラのシェイクを停止
    if (camera_) {
        camera_->StopShake();

        // オフセットを初期値に戻す
        camera_->SetOrbitingOffset(initialCameraOffset_);
    }
}

///-------------------------------------------///
/// ApproachCameraフェーズの更新
///-------------------------------------------///
void GameOverAnimation::UpdateApproachCamera() {
    if (!camera_) {
        phase_ = Phase::DrawSprite;
        phaseTimer_ = 0.0f;
        return;
    }

    // Orbitingカメラの現在のオフセットを取得し、向きを保ったまま近づける。
    Vector3 currentOffset = camera_->GetOrbitingOffset();
    const float initialDistance = std::sqrt(
        initialCameraOffset_.x * initialCameraOffset_.x +
        initialCameraOffset_.y * initialCameraOffset_.y +
        initialCameraOffset_.z * initialCameraOffset_.z);
    Vector3 targetOffset = initialCameraOffset_;
    const float targetDistance = (std::min)(initialDistance, CAMERA_TARGET_DISTANCE);
    if (initialDistance > 0.001f) {
        targetOffset = initialCameraOffset_ * (targetDistance / initialDistance);
    }

    // オフセットを補間
    currentOffset.x += (targetOffset.x - currentOffset.x) * CAMERA_ZOOM_SPEED;
    currentOffset.y += (targetOffset.y - currentOffset.y) * CAMERA_ZOOM_SPEED;
    currentOffset.z += (targetOffset.z - currentOffset.z) * CAMERA_ZOOM_SPEED;

    // オフセットを設定
    camera_->SetOrbitingOffset(currentOffset);

    // 目標距離に到達したかチェック
    const float currentDistance = std::sqrt(
        currentOffset.x * currentOffset.x + currentOffset.y * currentOffset.y + currentOffset.z * currentOffset.z);
    if (std::abs(currentDistance - targetDistance) < 0.3f) {
        phase_ = Phase::DrawSprite;
        phaseTimer_ = 0.0f;
    }
}

///-------------------------------------------///
/// DrawSpriteフェーズの更新
///-------------------------------------------///
void GameOverAnimation::UpdateDrawSprite() {
    // スプライトをフェードイン
    if (spriteAlpha_ < 1.0f) {
        spriteAlpha_ += SPRITE_FADE_IN_SPEED;
        if (spriteAlpha_ > 1.0f) {
            spriteAlpha_ = 1.0f;
        }
        gameOverSprite_->SetColor(resultColor_);
    }

    // 一定時間表示
    phaseTimer_++;
    if (phaseTimer_ >= SPRITE_DISPLAY_TIME) {
        phase_ = Phase::ShakeSprite;
        phaseTimer_ = 0.0f;
    }
}

///-------------------------------------------///
/// ShakeSpriteフェーズの更新
///-------------------------------------------///
void GameOverAnimation::UpdateShakeSprite() {
    phaseTimer_++;

    // シェイクの強度を時間とともに増加
    float progress = phaseTimer_ / SHAKE_DURATION;
    float currentIntensity = SHAKE_INTENSITY_START +
        (SHAKE_INTENSITY_MAX - SHAKE_INTENSITY_START) * progress;

    // スプライトをシェイクさせる
    float shakeX = currentIntensity * std::sin(phaseTimer_ * SHAKE_FREQUENCY);
    float shakeY = currentIntensity * std::cos(phaseTimer_ * SHAKE_FREQUENCY * 1.5f);
    shakeOffset_ = { shakeX, shakeY };

    Vector2 newPos = originalSpritePos_;
    newPos.x += shakeOffset_.x;
    newPos.y += shakeOffset_.y;
    gameOverSprite_->SetPosition(newPos);

    // ブラックアウト
    blackAlpha_ += FADE_OUT_SPEED;
    if (blackAlpha_ > 1.0f) {
        blackAlpha_ = 1.0f;
    }
    blackSprite_->SetColor({ blackoutColor_.x, blackoutColor_.y, blackoutColor_.z, blackoutColor_.w * blackAlpha_ });

    // 完了判定
    if (phaseTimer_ >= SHAKE_DURATION || blackAlpha_ >= 1.0f) {
        isCompleted_ = true;
    }
}

