#pragma once

#include "application/Drawing/2d/Object2d.h"
#include <memory>
#include <vector>

class OptionUI {
public:
	enum class Context { Title, Game };
	enum class Action { None, Close, ReturnToTitle };

	void Initialize(Context context);
	void Open();
	Action Update();

private:
	enum class Row { Volume, Close, Title, Count };

	void SetVisible(bool visible);
	void UpdateSprites();

	Context context_ = Context::Title;
	Row selectedRow_ = Row::Volume;
	Vector2 volumeFillSize_{};
	Vector4 volumeLabelColor_{};
	Vector4 volumeFillColor_{};
	Vector4 closeLabelColor_{};
	Vector4 titleLabelColor_{};
	int volume_ = 100;

	Object2d dimSprite_;
	Object2d volumeLabel_;
	Object2d volumeTrack_;
	Object2d volumeFill_;
	Object2d closeLabel_;
	Object2d titleLabel_;
	std::vector<std::unique_ptr<Object2d>> customSprites_;
};
