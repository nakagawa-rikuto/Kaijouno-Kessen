#pragma once
///===Include===///
// エンジン
#include "Engine/Graphics/Particle/ParticleDefinition.h"
// C++ 標準ライブラリ
#include <vector>

namespace MiiEngine {
	///=====================================================///
	/// パーティクルの履歴を管理するクラス
	///=====================================================///
	class ParticleHistory {
	public:
		/// <summary>
		/// 空の編集履歴を作る。
		/// </summary>
		ParticleHistory() = default;

		/// <summary>
		/// 保存したエフェクトの編集履歴を解放する。
		/// </summary>
		~ParticleHistory() = default;

		/// <summary>
		/// 現在の編集状態を記録し、やり直し履歴と上限を超えた履歴を破棄する。
		/// </summary>
		/// <param name="state">状態</param>
		void PushState(const ParticleEffectDefinition& state);

		/// <summary>
		/// 履歴を 1 つ前へ戻し、その時点のエフェクト定義を返す。
		/// </summary>
		ParticleEffectDefinition Undo();

		/// <summary>
		/// 履歴を 1 つ先へ進め、その時点のエフェクト定義を返す。
		/// </summary>
		ParticleEffectDefinition Redo();

		/// <summary>
		/// 保存した編集状態を取り除き、履歴の位置をリセットする。
		/// </summary>
		void ClearHistory();

	public: ///===Getter===///
		// 履歴を 1 つ前へ戻せるかを返す。
		bool CanUndo() const;
		// 履歴を 1 つ先へ進められるかを返す。
		bool CanRedo() const;

	private: ///===メンバ変数===///
		static constexpr size_t kMaxHistorySize_ = 50;

		// 履歴のリスト
		std::vector<ParticleEffectDefinition> history_;
		// 現在の履歴のインデックス
		int currentIndex_ = -1;
	};
}
