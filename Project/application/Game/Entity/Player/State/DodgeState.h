#pragma once
///===Include===///
// 関連ヘッダー
#include "Base/PlayerState.h"
// Math
#include "Math/Vector3.h"

///=====================================================///
/// DodgeState
///=====================================================///
class DodgeState : public PlayerState {
public:
	/// <summary>
	/// 回避に使う移動方向を保存する。
	/// </summary>
	DodgeState(const Vector3& direction);

	/// <summary>
	/// 回避ステートを破棄する。
	/// </summary>
	~DodgeState() override = default;

	/// <summary>
	/// 回避フラグを立て、回避の加速と継続時間を初期化する。
	/// </summary>
	/// <param name="player">処理対象のプレイヤーを指すポインタ。</param>
	/// <param name="camera">現在のゲームカメラを指すポインタ。エントリ処理でカメラの状態や視点を使用する可能性がある。</param>
	void Enter(Player* player, MiiEngine::CameraCommon* camera) override;

	/// <summary>
	/// 回避の残り時間と速度を更新し、終了したら待機へ戻る。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 回避のクールダウンを開始し、回避フラグを解除する。
	/// </summary>
	void Finalize() override;

private: ///===メンバ変数===///
	/// ===状態=== ///
	struct State {
		float timer = 0.0f;		// タイマー
		float acceleration;		// 加速度
		Vector3 direction;		// 回避方向
		Vector3 velocity;		// 回避ベクトル
	};
	State state_{};

private: ///===メンバ関数===///
	/// <summary>
	/// 回避開始時の加速係数と継続時間を設定する。
	/// </summary>
	void StartAvoidance();

	/// <summary>
	/// 回避の残り時間をフレームの経過時間だけ減らす。
	/// </summary>
	void UpdateTimer();

	/// <summary>
	/// 回避中の速度を減衰させ、プレイヤーの移動へ反映する。
	/// </summary>
	void UpdateAvoidance();
};
