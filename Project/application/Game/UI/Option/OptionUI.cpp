#include "OptionUI.h"

#include "Service/Audio.h"
#include "Service/Input.h"
#include "Service/Sprite.h"
#include <algorithm>
#include <cmath>

namespace {
	constexpr int kController = 0;
	constexpr int kMaxVolume = 100;
	constexpr float kVolumeBarWidth = 688.0f;
	constexpr Vector4 kSelectedColor = { 1.0f, 1.0f, 0.0f, 1.0f };
	constexpr Vector4 kNormalColor = { 1.0f, 1.0f, 1.0f, 1.0f };

	void InitializeSprite(Object2d& sprite, const char* texture, const Vector2& position,
		const Vector2& size, const Vector2& scale, const Vector2& anchor) {
		sprite.Initialize(texture);
		sprite.SetPosition({ position.x * scale.x, position.y * scale.y });
		sprite.SetSize({ size.x * scale.x, size.y * scale.y });
		sprite.SetAnchorPoint(anchor);
		sprite.SetIsDraw(false);
	}
}

void OptionUI::Initialize(Context context) {
	context_ = context;
	scale_ = Service::Sprite::GetBaseScale();
	const Vector2 topLeft = { 0.0f, 0.0f };
	const Vector2 center = { 0.5f, 0.5f };

	InitializeSprite(dimSprite_, "White", topLeft, { 1920.0f, 1080.0f }, scale_, topLeft);
	dimSprite_.SetColor({ 0.0f, 0.0f, 0.0f, 0.7f });

	InitializeSprite(volumeLabel_, "OptionVolume", { 960.0f, 360.0f }, { 180.0f, 60.0f }, scale_, center);
	InitializeSprite(volumeTrack_, "White", { 608.0f, 407.0f }, { 704.0f, 44.0f }, scale_, topLeft);
	volumeTrack_.SetColor({ 0.28f, 0.28f, 0.28f, 1.0f });
	InitializeSprite(volumeFill_, "White", { 616.0f, 415.0f }, { kVolumeBarWidth, 28.0f }, scale_, topLeft);
	InitializeSprite(closeLabel_, "OptionClose", { 960.0f, 540.0f }, { 180.0f, 60.0f }, scale_, center);

	if (context_ == Context::Game) {
		InitializeSprite(titleLabel_, "OptionTitle", { 960.0f, 650.0f }, { 312.0f, 60.0f }, scale_, center);
	}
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
}

void OptionUI::UpdateSprites() {
	volumeLabel_.SetColor(selectedRow_ == Row::Volume ? kSelectedColor : kNormalColor);
	volumeFill_.SetColor(selectedRow_ == Row::Volume ? kSelectedColor : kNormalColor);
	closeLabel_.SetColor(selectedRow_ == Row::Close ? kSelectedColor : kNormalColor);
	titleLabel_.SetColor(selectedRow_ == Row::Title ? kSelectedColor : kNormalColor);

	const float fillRatio = static_cast<float>(volume_) / kMaxVolume;
	volumeFill_.SetIsDraw(volume_ > 0);
	volumeFill_.SetSize({ kVolumeBarWidth * fillRatio * scale_.x, 28.0f * scale_.y });
}
