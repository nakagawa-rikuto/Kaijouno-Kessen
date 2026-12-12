///===Include===///
// 対応するヘッダー
#include "OptionUI.h"

// ゲーム
#include "application/Game/UI/UILayout.h"
// サービス
#include "Service/Audio.h"
#include "Service/Input.h"
#include "Service/Sprite.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>

namespace {
	///-------------------------------------------///
	/// 選択中の項目を元の透明度を保った黄色で表示する
	///-------------------------------------------///
	Vector4 Highlight(const Vector4& color, bool selected) {
		return selected ? Vector4{ 1.0f, 1.0f, 0.0f, color.w } : color;
	}
}

///-------------------------------------------///
/// オプション画面のスプライトの表示状態を切り替える
///-------------------------------------------///
void OptionUI::SetVisible(bool visible) {
	dimSprite_.SetIsDraw(visible);
	volumeLabel_.SetIsDraw(visible);
	volumeTrack_.SetIsDraw(visible);
	volumeFill_.SetIsDraw(visible);
	closeLabel_.SetIsDraw(visible);
	titleLabel_.SetIsDraw(visible && context_ == Context::Game);
	for (const auto& sprite : customSprites_) {
		sprite->SetIsDraw(visible);
	}
}

///-------------------------------------------///
/// タイトルまたはゲーム中のレイアウトでオプション画面を作る
///-------------------------------------------///
void OptionUI::Initialize(Context context) {
	context_ = context;

	// タイトルとゲーム中で使うレイアウトを切り替える。
	const auto screen = context_ == Context::Game ? UILayout::Screen::GameOption : UILayout::Screen::TitleOption;
	const auto layout = UILayout::Load(screen);
	const auto scale = Service::Sprite::GetBaseScale();
	const auto initialize = [&](Object2d& sprite, const char* id) {
		UILayout::InitializeSprite(sprite, UILayout::Get(layout, id), scale);
	};

	// オプションの各スプライトを作り、ゲーム中はタイトルへ戻る項目も追加する。
	initialize(dimSprite_, "dim");
	initialize(volumeLabel_, "volumeLabel");
	initialize(volumeTrack_, "volumeTrack");
	initialize(volumeFill_, "volumeFill");
	initialize(closeLabel_, "closeLabel");
	if (context_ == Context::Game) {
		initialize(titleLabel_, "titleLabel");
		titleLabelColor_ = titleLabel_.GetColor();
	}

	// 音量バーと強調表示に使う元のサイズ・色を保存する。
	volumeFillSize_ = volumeFill_.GetSize();
	volumeLabelColor_ = volumeLabel_.GetColor();
	volumeFillColor_ = volumeFill_.GetColor();
	closeLabelColor_ = closeLabel_.GetColor();
	customSprites_ = UILayout::CreateCustomSprites(layout, scale);
	SetVisible(false);
}

///-------------------------------------------///
/// 現在のマスター音量を読み取り、音量の行を選択して画面を開く
///-------------------------------------------///
void OptionUI::Open() {
	Service::Audio::StartSound("OptionOpen");
	volumeDirection_ = 0;
	selectedRow_ = Row::Volume;
	volume_ = std::clamp(static_cast<int>(std::lround(Service::Audio::GetAllVolumeSound() * kMaxVolume_)),
		0, kMaxVolume_);
	SetVisible(true);
	UpdateSprites();
}

///-------------------------------------------///
/// 選択や音量変更を処理し、閉じるまたはタイトルへ戻る操作を返す
///-------------------------------------------///
OptionUI::Action OptionUI::Update() {
	// キャンセル入力で表示を閉じる。
	if (Service::Input::TriggerButton(kController_, ControllerButtonType::B) ||
		Service::Input::TriggerKey(DIK_ESCAPE) ||
		(context_ == Context::Game && Service::Input::TriggerButton(kController_, ControllerButtonType::Start))) {
		SetVisible(false);
		return Action::Close;
	}

	// 上下の入力を読み取り、画面にある項目の範囲で選択を循環させる。
	const bool up = Service::Input::TriggerButton(kController_, ControllerButtonType::DPadUP) ||
		Service::Input::TriggerKey(DIK_UP) || Service::Input::TriggerKey(DIK_W);
	const bool down = Service::Input::TriggerButton(kController_, ControllerButtonType::DPadDOWN) ||
		Service::Input::TriggerKey(DIK_DOWN) || Service::Input::TriggerKey(DIK_S);
	const int rowCount = static_cast<int>(context_ == Context::Game ? Row::Count : Row::Title);
	const int nextRow = static_cast<int>(selectedRow_) + static_cast<int>(down) - static_cast<int>(up);
	const auto row = static_cast<Row>((nextRow + rowCount) % rowCount);
	if (row != selectedRow_) {
		Service::Audio::StartSound("UiSelect");
	}
	selectedRow_ = row;

	// 音量の行では左右の入力を反映し、それ以外では決定操作を受け付ける。
	if (selectedRow_ == Row::Volume) {
		const bool left = Service::Input::PushButton(kController_, ControllerButtonType::DPadLEFT) ||
			Service::Input::PushKey(DIK_LEFT) || Service::Input::PushKey(DIK_A);
		const bool right = Service::Input::PushButton(kController_, ControllerButtonType::DPadRIGHT) ||
			Service::Input::PushKey(DIK_RIGHT) || Service::Input::PushKey(DIK_D);
		const int direction = static_cast<int>(right) - static_cast<int>(left);
		const int nextVolume = std::clamp(volume_ + direction, 0, kMaxVolume_);
		if (nextVolume != volume_) {
			volume_ = nextVolume;
			Service::Audio::AllVolumeSound(static_cast<float>(volume_) / kMaxVolume_);

			// オプション中も進む時計で、長押し時の試聴音を間引く。
			const auto now = std::chrono::steady_clock::now();
			if (direction != volumeDirection_ || now >= nextVolumeSound_) {
				Service::Audio::StartSound(direction > 0 ? "VolumeUp" : "VolumeDown");
				nextVolumeSound_ = now + std::chrono::milliseconds(110);
			}
		}
		volumeDirection_ = direction;
	} else if (Service::Input::TriggerButton(kController_, ControllerButtonType::A) ||
		Service::Input::TriggerKey(DIK_SPACE) || Service::Input::TriggerKey(DIK_RETURN)) {
		Service::Audio::StartSound("UiConfirm");
		SetVisible(false);
		return selectedRow_ == Row::Close ? Action::Close : Action::ReturnToTitle;
	}

	UpdateSprites();
	return Action::None;
}

///-------------------------------------------///
/// 音量バーの長さと、選択行の強調表示を更新する
///-------------------------------------------///
void OptionUI::UpdateSprites() {
	// オプションの値を表示する各スプライトに反映する。
	volumeLabel_.SetColor(Highlight(volumeLabelColor_, selectedRow_ == Row::Volume));
	volumeFill_.SetColor(Highlight(volumeFillColor_, selectedRow_ == Row::Volume));
	closeLabel_.SetColor(Highlight(closeLabelColor_, selectedRow_ == Row::Close));
	if (context_ == Context::Game) {
		titleLabel_.SetColor(Highlight(titleLabelColor_, selectedRow_ == Row::Title));
	}

	const float fillRatio = static_cast<float>(volume_) / kMaxVolume_;
	volumeFill_.SetIsDraw(volume_ > 0);
	volumeFill_.SetSize({ volumeFillSize_.x * fillRatio, volumeFillSize_.y });
}
