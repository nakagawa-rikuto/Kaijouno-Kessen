#include "OptionUI.h"

#include "application/Game/UI/UILayout.h"
#include "Service/Audio.h"
#include "Service/Input.h"
#include "Service/Sprite.h"
#include <algorithm>
#include <cmath>

namespace {
	constexpr int kController = 0;
	constexpr int kMaxVolume = 100;
	Vector4 Highlight(const Vector4& color, bool selected) {
		return selected ? Vector4{ 1.0f, 1.0f, 0.0f, color.w } : color;
	}
}

void OptionUI::Initialize(Context context) {
	context_ = context;
	const auto screen = context_ == Context::Game ? UILayout::Screen::GameOption : UILayout::Screen::TitleOption;
	const auto layout = UILayout::Load(screen);
	const auto scale = Service::Sprite::GetBaseScale();
	const auto initialize = [&](Object2d& sprite, const char* id) {
		UILayout::InitializeSprite(sprite, UILayout::Get(layout, id), scale);
	};

	initialize(dimSprite_, "dim");
	initialize(volumeLabel_, "volumeLabel");
	initialize(volumeTrack_, "volumeTrack");
	initialize(volumeFill_, "volumeFill");
	initialize(closeLabel_, "closeLabel");
	if (context_ == Context::Game) {
		initialize(titleLabel_, "titleLabel");
		titleLabelColor_ = titleLabel_.GetColor();
	}

	volumeFillSize_ = volumeFill_.GetSize();
	volumeLabelColor_ = volumeLabel_.GetColor();
	volumeFillColor_ = volumeFill_.GetColor();
	closeLabelColor_ = closeLabel_.GetColor();
	customSprites_ = UILayout::CreateCustomSprites(layout, scale);
	SetVisible(false);
}

void OptionUI::Open() {
	selectedRow_ = Row::Volume;
	volume_ = std::clamp(static_cast<int>(std::lround(Service::Audio::GetAllVolumeSound() * kMaxVolume)),
		0, kMaxVolume);
	SetVisible(true);
	UpdateSprites();
}

OptionUI::Action OptionUI::Update() {
	if (Service::Input::TriggerButton(kController, ControllerButtonType::B) ||
		Service::Input::TriggerKey(DIK_ESCAPE) ||
		(context_ == Context::Game && Service::Input::TriggerButton(kController, ControllerButtonType::Start))) {
		SetVisible(false);
		return Action::Close;
	}

	const bool up = Service::Input::TriggerButton(kController, ControllerButtonType::DPadUP) ||
		Service::Input::TriggerKey(DIK_UP) || Service::Input::TriggerKey(DIK_W);
	const bool down = Service::Input::TriggerButton(kController, ControllerButtonType::DPadDOWN) ||
		Service::Input::TriggerKey(DIK_DOWN) || Service::Input::TriggerKey(DIK_S);
	const int rowCount = static_cast<int>(context_ == Context::Game ? Row::Count : Row::Title);
	const int nextRow = static_cast<int>(selectedRow_) + static_cast<int>(down) - static_cast<int>(up);
	selectedRow_ = static_cast<Row>((nextRow + rowCount) % rowCount);

	if (selectedRow_ == Row::Volume) {
		const bool left = Service::Input::PushButton(kController, ControllerButtonType::DPadLEFT) ||
			Service::Input::PushKey(DIK_LEFT) || Service::Input::PushKey(DIK_A);
		const bool right = Service::Input::PushButton(kController, ControllerButtonType::DPadRIGHT) ||
			Service::Input::PushKey(DIK_RIGHT) || Service::Input::PushKey(DIK_D);
		const int nextVolume = std::clamp(volume_ + static_cast<int>(right) - static_cast<int>(left), 0, kMaxVolume);
		if (nextVolume != volume_) {
			volume_ = nextVolume;
			Service::Audio::AllVolumeSound(static_cast<float>(volume_) / kMaxVolume);
		}
	} else if (Service::Input::TriggerButton(kController, ControllerButtonType::A) ||
		Service::Input::TriggerKey(DIK_SPACE) || Service::Input::TriggerKey(DIK_RETURN)) {
		SetVisible(false);
		return selectedRow_ == Row::Close ? Action::Close : Action::ReturnToTitle;
	}

	UpdateSprites();
	return Action::None;
}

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

void OptionUI::UpdateSprites() {
	volumeLabel_.SetColor(Highlight(volumeLabelColor_, selectedRow_ == Row::Volume));
	volumeFill_.SetColor(Highlight(volumeFillColor_, selectedRow_ == Row::Volume));
	closeLabel_.SetColor(Highlight(closeLabelColor_, selectedRow_ == Row::Close));
	if (context_ == Context::Game) {
		titleLabel_.SetColor(Highlight(titleLabelColor_, selectedRow_ == Row::Title));
	}

	const float fillRatio = static_cast<float>(volume_) / kMaxVolume;
	volumeFill_.SetIsDraw(volume_ > 0);
	volumeFill_.SetSize({ volumeFillSize_.x * fillRatio, volumeFillSize_.y });
}
