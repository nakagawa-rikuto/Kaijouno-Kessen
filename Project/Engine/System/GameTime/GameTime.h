#pragma once
/// ===Include=== ///

namespace MiiEngine {
	///=====================================================///
	/// DeltaTime
	///=====================================================///
	class GameTime {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		GameTime() = default;

		/// <summary>
		/// デストラクタ。
		/// </summary>
		~GameTime() = default;

	public: ///===Setter===///
		// デルタタイムの設定
		void SetGameTime(const float& deltaTime);

	public: ///===Getter===///
		// デルタタイムの取得
		const float& GetGameTime() const;

	private: ///===メンバ変数===///
		// GameTime
		float gameTime_ = 1.0f / 60.0f;
	};
}

