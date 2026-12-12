///===Include===///
// 対応するヘッダー
#include "BossDangerAreaAttackState.h"
// サービス
#include "Service/Audio.h"
// ゲーム
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
#include "application/Game/Entity/Enemy/BossEnemy/State/Attack/Close/BossDiveAttackState.h"
#include "application/Game/Entity/Enemy/BossEnemy/State/Move/BossMoveState.h"
#include "application/Game/Entity/Player/Player.h"
#include "application/Game/Object/GameGround/GroundOcean.h"
// 数学
#include "Math/sMath.h"
// サービス
#include "Service/Particle.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>
#include <memory>

///-------------------------------------------///
/// 地上戦への移行攻撃を開始し、範囲予告の設定を有効な値に補正する
///-------------------------------------------///
void BossDangerAreaAttackState::Enter(BossEnemy* boss) {
	boss_ = boss;
	Service::Audio::StartSound("BossPhaseWarning");
	boss_->SetVelocity({});

	// 範囲攻撃の調整値を読み込み、時間と半径が有効になるよう補正する。
	component_ = boss_->GetComponentParameters().dangerAreaAttack;
	component_.warningDuration = (std::max)(component_.warningDuration, 0.01f);
	component_.placementInterval = (std::max)(component_.placementInterval, 0.01f);
	component_.placementRadius = (std::max)(component_.placementRadius, 0.0f);
	component_.radius = (std::max)(component_.radius, 0.01f);
	component_.stageHalfExtent = (std::max)(component_.stageHalfExtent, 0.0f);
}

///-------------------------------------------///
/// 高度を戻しながら範囲攻撃を配置・発動し、全範囲を処理したらダイブへ移る
///-------------------------------------------///
void BossDangerAreaAttackState::Update() {
	const float deltaTime = boss_->GetDeltaTime();
	elapsed_ += deltaTime;

	// 通常ダイブの途中で移行した場合も、空中へ戻ってから最後のダイブを行う。
	Vector3 bossPosition = boss_->GetTransform().translate;
	const float hoverY = boss_->GetGroundYPos() + boss_->GetOBB().halfSize.y + BossMoveState::kHoverHeight;
	if (bossPosition.y < hoverY) {
		constexpr float kRiseSpeed = 24.0f;
		bossPosition.y = (std::min)(bossPosition.y + kRiseSpeed * deltaTime, hoverY);
		boss_->SetTranslate(bossPosition);
	}

	// 期限を迎えた範囲を発動し、予定時刻に達した次の範囲を置く。
	ResolveDueAreas();
	while (placedCount_ < kAreaCount && elapsed_ >= static_cast<double>(placedCount_) * component_.placementInterval) {
		PlaceArea();
		++placedCount_;
	}

	// 最後の範囲が発動し終わったら、地上戦へつなぐダイブを開始する。
	if (placedCount_ == kAreaCount && areas_.empty()) {
		boss_->ChangeState(std::make_unique<BossDiveAttackState>(BossDiveAttackState::Landing::GroundBattle));
	}
}

///-------------------------------------------///
/// プレイヤー周辺の地点を選んで危険範囲を表示し、爆発時刻を記録する
///-------------------------------------------///
void BossDangerAreaAttackState::PlaceArea() {
	const Player& player = *boss_->GetPlayer();
	const Vector3 playerPosition = player.GetTransform().translate;

	// プレイヤーを中心とした円内に一様な分布で候補位置を選ぶ。
	std::uniform_real_distribution<float> unit(0.0f, 1.0f);
	const float angle = unit(random_) * (2.0f * Math::Pi());
	const float distance = std::sqrt(unit(random_)) * component_.placementRadius;
	const float extent = component_.stageHalfExtent;

	// ステージ端で範囲を切り詰めても、配置地点をプレイヤー中心の円内に収める。
	const auto clampToStage = [extent](float position, float playerCoordinate) {
		return std::clamp(position, (std::min)(-extent, playerCoordinate), (std::max)(extent, playerCoordinate));
	};
	const Vector3 position{
		clampToStage(playerPosition.x + distance * std::cos(angle), playerPosition.x),
		player.GetGroundYPos(),
		clampToStage(playerPosition.z + distance * std::sin(angle), playerPosition.z)
	};

	// 危険範囲を表示し、その爆発予定時刻を登録する。
	auto& pending = areas_.emplace_back(PendingArea{BossDangerArea{}, elapsed_ + component_.warningDuration});
	pending.area.SetPosition(position);
	pending.area.SetRadius(component_.radius);
	pending.area.Show();
}

///-------------------------------------------///
/// 爆発予定時刻に達した危険範囲を処理し、命中数をまとめて適用する
///-------------------------------------------///
void BossDangerAreaAttackState::ResolveDueAreas() {
	Player& player = *boss_->GetPlayer();
	const Vector3 playerPosition = player.GetTransform().translate;
	uint32_t damageCount = 0;
	Vector3 damageSource{};

	// 時刻に達した範囲を爆発させ、水しぶきと命中数を集計する。
	while (!areas_.empty() && areas_.front().impactTime <= elapsed_) {
		const auto& area = areas_.front().area;
		Service::Audio::StartSound("BossPhaseExplosion");
		Service::Particle::Emit("Explosion", area.GetPosition());
		constexpr float kMinimumImpactRadius = 2.0f;
		constexpr float kImpactStrength = 2.0f;
		boss_->GetGroundOcean()->AddImpactSplash(area.GetPosition(), (std::max)(component_.radius, kMinimumImpactRadius), kImpactStrength);
		if (area.Contains(playerPosition)) {
			++damageCount;
			damageSource = area.GetPosition();
		}
		areas_.pop_front();
	}

	// 同じ更新で発生した判定は合算し、無敵時間の判定を一度だけ行う。
	if (damageCount > 0) {
		player.ReceiveDamage(damageCount, damageSource);
	}
}

///-------------------------------------------///
/// 残っている危険範囲と予告を解放し、ステートを終了する
///-------------------------------------------///
void BossDangerAreaAttackState::Finalize() {
	areas_.clear();
	BossState::Finalize();
}
