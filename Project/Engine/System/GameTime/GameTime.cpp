///===Include===///
// 対応するヘッダー
#include "GameTime.h"

namespace MiiEngine {
	///-------------------------------------------///
	/// Setter
	///-------------------------------------------///
	void GameTime::SetGameTime(const float& deltaTime) { gameTime_ = deltaTime; }

	///-------------------------------------------///
	/// Getter
	///-------------------------------------------///
	const float& GameTime::GetGameTime() const { return gameTime_; }
}