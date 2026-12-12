///===Include===///
// 対応するヘッダー
#include "ParticleHistory.h"

namespace MiiEngine {
	///-------------------------------------------///
	/// 履歴を 1 つ前へ戻せるかを返す
	///-------------------------------------------///
	bool ParticleHistory::CanUndo() const { return currentIndex_ > 0; }

	///-------------------------------------------///
	/// 履歴を 1 つ先へ進められるかを返す
	///-------------------------------------------///
	bool ParticleHistory::CanRedo() const { return currentIndex_ < static_cast<int>(history_.size()) - 1; }

	///-------------------------------------------///
	/// 現在の編集状態を記録し、やり直し履歴と上限を超えた履歴を破棄する
	///-------------------------------------------///
	void ParticleHistory::PushState(const ParticleEffectDefinition& state) {
		// Undo 後に編集した場合は、現在位置より後ろのやり直し履歴を破棄する。
		if (currentIndex_ < static_cast<int>(history_.size()) - 1) {
			history_.erase(history_.begin() + currentIndex_ + 1, history_.end());
		}

		// 履歴に追加して、インデックスを進める
		history_.push_back(state);
		currentIndex_ = static_cast<int>(history_.size()) - 1;

		// 上限を超えたら最も古い状態を取り除く。
		if (history_.size() > kMaxHistorySize_) {
			history_.erase(history_.begin());
			currentIndex_--;
		}
	}

	///-------------------------------------------///
	/// 履歴を 1 つ前へ戻し、その時点のエフェクト定義を返す
	///-------------------------------------------///
	ParticleEffectDefinition ParticleHistory::Undo() {
		if (CanUndo()) {
			currentIndex_--;
		}
		return history_[currentIndex_];
	}

	///-------------------------------------------///
	/// 履歴を 1 つ先へ進め、その時点のエフェクト定義を返す
	///-------------------------------------------///
	ParticleEffectDefinition ParticleHistory::Redo() {
		if (CanRedo()) {
			currentIndex_++;
		}
		return history_[currentIndex_];
	}

	///-------------------------------------------///
	/// 保存した編集状態を取り除き、履歴の位置をリセットする
	///-------------------------------------------///
	void ParticleHistory::ClearHistory() {
		history_.clear();
		currentIndex_ = -1;
	}
}
