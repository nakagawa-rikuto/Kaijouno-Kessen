///===Include===///
// 対応するヘッダー
#include "SceneTransitionBase.h"
// サービス
#include "Service/DeltaTime.h"

namespace MiiEngine {

	///-------------------------------------------///
	/// Getter
	///-------------------------------------------///
	bool SceneTransitionBase::IsFading() const { return animation_.isPlaying; }

	///-------------------------------------------///
	/// 完了したか
	///-------------------------------------------///
	bool SceneTransitionBase::IsFinished() const { return animation_.isFinished; }

	///-------------------------------------------///
	/// 現在の状態
	///-------------------------------------------///
	FadeState SceneTransitionBase::GetState() const { return currentState_; }

	///-------------------------------------------///
	/// フェードインの更新時に呼び出される処理を行う関数。
	///-------------------------------------------///
	void SceneTransitionBase::OnFadeInUpdate() {}

	///-------------------------------------------///
	/// フェードアウトの進行に応じた更新処理を行います。
	///-------------------------------------------///
	void SceneTransitionBase::OnFadeOutUpdate() {}

	///-------------------------------------------///
	/// フェードイン開始処理
	///-------------------------------------------///
	void SceneTransitionBase::StartFadeIn(float duration) {
		// 設定
		animation_.isPlaying = true;
		animation_.isFinished = false;
		animation_.currentTime = 0.0f;
		animation_.duration = duration;
		currentState_ = FadeState::FadeIn;
	}

	///-------------------------------------------///
	/// フェードアウト開始処理
	///-------------------------------------------///
	void SceneTransitionBase::StartFadeOut(float duration) {

		// 設定
		animation_.isPlaying = true;
		animation_.isFinished = false;
		animation_.currentTime = 0.0f;
		animation_.duration = duration;
		currentState_ = FadeState::FadeOut;
	}

	///-------------------------------------------///
	/// フェードインの更新処理
	///-------------------------------------------///
	void SceneTransitionBase::FadeInUpdate() {
		// 早期リターン
		if (!animation_.isPlaying || animation_.isFinished || currentState_ != FadeState::FadeIn) {
			return;
		}

		// 経過時間を加算
		animation_.currentTime += Service::DeltaTime::GetDeltaTime();

		/// ===フェードインの更新処理=== ///
		OnFadeInUpdate();
	}

	///-------------------------------------------///
	/// フェードアウトの更新処理
	///-------------------------------------------///
	void SceneTransitionBase::FadeOutUpdate() {
		// 早期リターン
		if (!animation_.isPlaying || animation_.isFinished || currentState_ != FadeState::FadeOut) {
			return;
		}

		// 経過時間を加算
		animation_.currentTime += Service::DeltaTime::GetDeltaTime();

		/// ===フェードアウトの更新処理=== ///
		OnFadeOutUpdate();
	}

	///-------------------------------------------///
	/// 描画処理
	///-------------------------------------------///
	void SceneTransitionBase::Draw() {
		// 基底クラスでは何もしない
	}

	///-------------------------------------------///
	/// リセット
	///-------------------------------------------///
	void SceneTransitionBase::Reset() {
		animation_.isPlaying = false;
		animation_.isFinished = false;
		animation_.currentTime = 0.0f;
		animation_.duration = 1.0f;
		currentState_ = FadeState::None;
	}
}