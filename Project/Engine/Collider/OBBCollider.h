#pragma once
///===Include===///
// エンジン
#include "Engine/Collider/Base/Collider.h"

namespace MiiEngine {
    ///-------------------------------------------///
    /// OBBCollider
    ///-------------------------------------------///
    class OBBCollider : public Collider {
    public:
        /// <summary>
        /// コンストラクタ。
        /// </summary>
        OBBCollider() = default;

        /// <summary>
        /// デストラクタ。
        /// </summary>
        ~OBBCollider() = default;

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
        /// <param name="mode">描画モードを指定するBlendMode値。描画の合成やブレンド動作を決定します。</param>
        virtual void Draw(BlendMode mode) override;

        /// <summary>
        /// ImGui情報の更新
        /// </summary>
        virtual void Information()override;

        /// <summary>
        /// 衝突処理
        /// </summary>
        /// <param name="collider">衝突した相手の Collider へのポインタ。衝突対象に関する情報を表します。</param>
        virtual void OnCollision(Collider* collider) override;

    public: ///===Setter===///
        // OBBの設定
        void SetHalfSize(const Vector3& halfSize);

    public: ///===Getter===///
        // OBBの取得
        OBB GetOBB() const;

    protected: ///===メンバ変数===///
        OBB obb_;

    private: ///===メンバ関数===///
        // OBBのAxisをQuaternionから設定
        void SetOBBAxisFromQuaternion(OBB& obb, const Quaternion& rotate);
    };
}

