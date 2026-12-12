#pragma once

///===Include===///
// ゲーム
#include "application/Drawing/2d/Object2d.h"
// C++ 標準ライブラリ
#include <chrono>
#include <memory>
#include <vector>

class OptionUI {
public:
	enum class Context { Title, Game };
	enum class Action { None, Close, ReturnToTitle };

	/// <summary>
	/// タイトルまたはゲーム中のレイアウトでオプション画面を作る。
	/// </summary>
	void Initialize(Context context);

	/// <summary>
	/// 現在のマスター音量を読み取り、音量の行を選択して画面を開く。
	/// </summary>
	void Open();

	/// <summary>
	/// 選択や音量変更を処理し、閉じるまたはタイトルへ戻る操作を返す。
	/// </summary>
	Action Update();

private: ///===メンバ変数===///
	static constexpr int kController_ = 0;
	static constexpr int kMaxVolume_ = 100;

	enum class Row { Volume, Close, Title, Count };

private: ///===メンバ関数===///
	// オプション画面のスプライトの表示状態を切り替える。
	void SetVisible(bool visible);

	/// <summary>
	/// 音量バーの長さと、選択行の強調表示を更新する。
	/// </summary>
	void UpdateSprites();

private: ///===メンバ変数===///
	Context context_ = Context::Title;
	Row selectedRow_ = Row::Volume;
	Vector2 volumeFillSize_{};
	Vector4 volumeLabelColor_{};
	Vector4 volumeFillColor_{};
	Vector4 closeLabelColor_{};
	Vector4 titleLabelColor_{};
	int volume_ = kMaxVolume_;
	int volumeDirection_ = 0;
	std::chrono::steady_clock::time_point nextVolumeSound_{};

	Object2d dimSprite_;
	Object2d volumeLabel_;
	Object2d volumeTrack_;
	Object2d volumeFill_;
	Object2d closeLabel_;
	Object2d titleLabel_;
	std::vector<std::unique_ptr<Object2d>> customSprites_;
};
