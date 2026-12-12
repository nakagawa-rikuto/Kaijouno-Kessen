#pragma once
///===Include===///
// エンジン
#include "Engine/Collider/Base/Collider.h"

namespace MiiEngine {
	///=====================================================///
	/// SphereCollider
	///=====================================================///
	class SphereCollider : public Collider {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		SphereCollider() = default;

		/// <summary>
		/// デストラクタ。
		/// </summary>
		~SphereCollider() = default;

		/// <summary>
		/// 初期化処理
		/// </summary>
		virtual void Initialize() override;

		/// <summary>
		/// 更新処理
		/// </summary>
		virtual void Update() override;

		/// <summary>
		/// 描画処理
		/// </summary>
		/// <param name="mode">描画に使用するブレンドモード。BlendMode 型の値で合成方法を指定します。</param>
		virtual void Draw(BlendMode mode) override;

		/// <summary>
		/// ImGui情報の更新
		/// </summary>
		virtual void Information()override;

		/// <summary>
		/// 衝突処理
		/// </summary>
		/// <param name="collider">衝突対象のコライダへのポインタ。衝突したオブジェクトの情報にアクセスするために使用される。</param>
		virtual void OnCollision(Collider* collider) override;

	public: ///===Setter===///
		// Sphereの設定
		void SetRadius(const float& radius);

	public: ///===Getter===///
		// Sphereの取得
		Sphere GetSphere()const;

	private: ///===メンバ変数===///
		Sphere sphere_;
	};
}

