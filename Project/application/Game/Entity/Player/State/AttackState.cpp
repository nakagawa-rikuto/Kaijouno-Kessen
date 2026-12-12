///===Include===///
// 対応するヘッダー
#include "AttackState.h"
// サービス
#include "Service/Audio.h"
// Service
#include "Service/Input.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// エンジン
#include "Engine/Camera/FollowCamera.h"
// GroundOcean
#include <application/Game/Object/GameGround/GroundOcean.h>
// State
#include "RootState.h"
// Math
#include "Math/sMath.h"
#include "Math/TransformationMath.h"

///-------------------------------------------///
/// 攻撃種別とコンボ・踏み込みの初期値を設定する
///-------------------------------------------///
AttackState::AttackState(Type type) : type_(type) {
	// 攻撃アニメーションの名前を設定
	attackAnimationNames_ = { "Attack1", "Attack2", "Attack3" };

	// コンボ受付開始のアニメーションの進捗
	comboAcceptNormalizeTime_ = 0.8f;

	// アニメーション終了後のコンボ受付時間
	comboAcceptExtraTime_ = 0.2f;

	// 攻撃開始時の前方移動の強さを初期化
	moveForwardStrength_ = 0.5f;
}

///-------------------------------------------///
/// ビームの発射または近接コンボの初段を開始する
///-------------------------------------------///
void AttackState::Enter(Player* player, MiiEngine::CameraCommon* camera) {
	// 引数の取得
	player_ = player;
	camera_ = camera;

	// ビーム発射を予約し、発射後の硬直を設定する。
	if (type_ == Type::Beam) {
		if (auto* followCamera = dynamic_cast<MiiEngine::FollowCamera*>(camera_)) {
			followCamera->SetStick({ 0.0f, 0.0f });
		}
		beamRecoveryRemaining_ = player_->GetParameters().rangedAttack.recoveryTime;
		player_->PlayAnimation("Root", true);
		player_->SetActiveAttackFlag(true);
		player_->QueueBeamShot();
		return;
	}

	// 攻撃の開始
	StartAttack(0);

	// 前方に移動
	moveForwardOnAttackStart();

	// 攻撃のアクティブフラグを設定
	player_->SetActiveAttackFlag(isAttacking_);
}

///-------------------------------------------///
/// ビーム発射後の硬直、または近接攻撃の進行とコンボ受付を更新する
///-------------------------------------------///
void AttackState::Update() {
	// 減速処理
	PlayerState::ApplyDeceleration(kAttackDeceleration);

	// ビームの硬直が終了したら待機へ戻る。
	if (type_ == Type::Beam) {
		beamRecoveryRemaining_ -= player_->GetDeltaTime();
		if (beamRecoveryRemaining_ <= 0.0f) {
			player_->ChangState(std::make_unique<RootState>());
		}
		return;
	}

	// 最終段では次のコンボを受け付けない。
	bool isLastAttack = (attackIndex_ >= static_cast<int>(attackAnimationNames_.size()) - 1);

	// 攻撃中の処理
	if (isAttacking_) {
		// アニメーションの進行率から次段の入力受付を開始する。
		float normalizeTime = player_->GetAnimationNormalizeTime();

		// 最後の攻撃以外ならコンボの受付
		if (!canCombo_ && !isLastAttack && normalizeTime >= comboAcceptNormalizeTime_) {
			canCombo_ = true;
		}

		// アニメーションが終了したら
		if (player_->IsAnimationFinished()) {
			isAttacking_ = false;
			player_->GetWeapon()->EndAttack();

			// 最後の攻撃なら強制終了
			if (isLastAttack) {
				canCombo_ = false;
			}

			// コンボ受付タイマーの計測開始
			comboAcceptTimer_ = 0.0f;
		}
	} else if (canCombo_) {
		// 時間の更新
		comboAcceptTimer_ += player_->GetDeltaTime();

		// コンボ受付が終了したら
		if (comboAcceptTimer_ >= comboAcceptExtraTime_) {
			canCombo_ = false;
		}
	}

	// コンボ受付中の押下で次の一撃を予約する。
	if (canCombo_ && player_->IsMeleeAttackTriggered()) {
		comboQueued_ = true;
	}

	// 現在のアニメーションが終了してから、予約した攻撃を開始する
	if (!isAttacking_ && comboQueued_) {
		moveForwardStrength_ = 2.5f;
		StartAttack(attackIndex_ + 1);
		moveForwardOnAttackStart();
	}

	// 攻撃とコンボ受付がどちらも終了したら待機へ戻る。
	if (!isAttacking_ && !canCombo_) {
		player_->ChangState(std::make_unique<RootState>());
	}
}

///-------------------------------------------///
/// 攻撃フラグと武器の判定を解除し、ステートを終了する
///-------------------------------------------///
void AttackState::Finalize() {
	player_->GetWeapon()->EndAttack();
	CancelAttack(); // 攻撃状態をリセット
	player_->SetActiveAttackFlag(isAttacking_); // 攻撃終了
	PlayerState::Finalize();
}

///-------------------------------------------///
/// 指定段の近接攻撃アニメーションと武器の追従を開始する
///-------------------------------------------///
void AttackState::StartAttack(int attackIndex) {
	attackIndex_ = attackIndex;
	player_->PlayAnimation(attackAnimationNames_[attackIndex_], false);
	player_->GetWeapon()->BeginAnimationAttack();
	Service::Audio::StartSound("PlayerSlash");

	isAttacking_ = true;
	canCombo_ = false;
	comboQueued_ = false;
	comboAcceptTimer_ = 0.0f;
}

///-------------------------------------------///
/// コンボの予約と武器の攻撃状態をリセットする
///-------------------------------------------///
void AttackState::CancelAttack() {
	isAttacking_ = false;
	canCombo_ = false;
	comboQueued_ = false;
	comboAcceptTimer_ = 0.0f;
	attackIndex_ = 0;
}

///-------------------------------------------///
/// 攻撃開始時に正面方向へ踏み込み、水面に波紋を出す
///-------------------------------------------///
void AttackState::moveForwardOnAttackStart() {
	// 見栄え向上のために少し攻撃方向に進む
	Vector3 forward = Math::RotateVector({ 0.0f, 0.0f, 1.0f }, player_->GetTransform().rotate);
	forward.y = 0.0f;
	if (forward.x != 0.0f || forward.z != 0.0f) {
		forward = Normalize(forward);
		player_->SetVelocity(forward * moveForwardStrength_);
	}

	// 波紋を出す
	player_->GetGroundOcean()->AddRipple(player_->GetTransform().translate, 0.1f, 1.5f);
}

///-------------------------------------------///
/// マウスレイと水平面の交点を求め、プレイヤーをその方向へ回転させる
///-------------------------------------------///
void AttackState::FaceMouseDirection() {
	// 現在のデバイスがキーボードでない場合は処理を中止
	if (Service::Input::GetActiveDevice() != DeviceType::Keyboard) return;

	// マウスの位置を取得
	POINT mousePos = Service::Input::GetMousePosition();
	Vector2 mousePosVec2 = { static_cast<float>(mousePos.x), static_cast<float>(mousePos.y) };

	// プレイヤーのY座標の平面とマウスレイの交点を取得（Y軸は使用しないためプレイヤーの高さで固定）
	float playerY = player_->GetTransform().translate.y;
	std::optional<Vector3> hitPos = Math::ScreenToWorldOnPlane(mousePosVec2, playerY);
	if (!hitPos.has_value()) return;

	// プレイヤーから交点への方向（XZ平面のみ）
	Vector3 toMouse = hitPos.value() - player_->GetTransform().translate;
	toMouse.y = 0.0f;
	if (toMouse.x == 0.0f && toMouse.z == 0.0f) return;
	toMouse = Normalize(toMouse);

	// Yaw角を求める
	float yawRad = std::atan2(toMouse.x, toMouse.z);
	float yawDeg = yawRad * (180.0f / Math::Pi());
	Quaternion targetRotate = Math::EulerToQuaternion({ 0.0f, yawDeg, 0.0f });

	// 現在の回転から目標の回転へ滑らかに補間
	Quaternion currentRotate = player_->GetTransform().rotate;
	Quaternion newRotate = Math::SLerp(currentRotate, targetRotate, rotationLerpSpeed_ * player_->GetDeltaTime());
	player_->SetRotate(newRotate);
}
