#pragma once
///===Include===///
// Math
#include "Math/Vector3.h"
#include "Math/Quaternion.h"
// エンジン
#include "Engine/DataInfo/LineObjectData.h"
// C++
#include <vector>
#include <string>

///-------------------------------------------///
/// 軌道のチャンネルデータ構造体
///-------------------------------------------///
struct TrajectoryChannel {
    std::string name; // チャンネル名
    Vector3 color = { 1.0f, 1.0f, 1.0f };   // チャンネルの表示色
    bool enabled = true;     // チャンネルが有効かどうか
    std::vector<MiiEngine::BezierControlPointData> points; // ベジェ曲線の制御点リスト

    /// <summary>
    /// コンストラクタ。
    /// </summary>
    TrajectoryChannel() = default;
    /// <summary>
    /// コンストラクタ。
    /// </summary>
    TrajectoryChannel(const std::string& channelName, const Vector3& channelColor);
};

///-------------------------------------------///
/// 攻撃データ構造体
///-------------------------------------------///
struct AttackData {
    // ===定数定義=== //
    static constexpr int kDefaultBezierSegments = 20;   // デフォルトのベジェ曲線分割数
    static constexpr float kDefaultWeaponLength = 8.0f; // デフォルトの武器距離
    static constexpr float kControlPointSize = 1.5f;    // 制御点の表示サイズ

    // ===基本情報=== //
    std::string attackName;              // 攻撃名
    std::string description;             // 説明
    int attackID;                        // 攻撃ID（ユニーク）

    // ===タイミング設定=== //
    float activeDuration;                // 攻撃のアクティブ時間（秒）
    float comboWindowTime;               // コンボ受付時間（秒）
    float cooldownTime;                  // クールダウン時間（秒）

    /// ===軌道設定=== ///
    std::vector<TrajectoryChannel> trajectories;
    int curveSegments;                   // 曲線の分割数
    float weaponLength;                  // 武器の距離

    // ===コンボ設定=== //
    bool canComboToNext;                 // 次のコンボに繋げるか
    int nextComboID;                     // 次のコンボのID
    std::vector<int> branchComboIDs;     // 分岐可能なコンボID（複数選択肢）

    // ===プレイヤーの動き=== //
    float moveSpeedMultiplier;           // 攻撃中の移動速度倍率（0.0～1.0）
    Vector3 rootMotion;                  // ルートモーション（前進など）

    // ===デバッグ/プレビュー用=== //
    bool showTrajectory;                 // 軌道を表示するか

public:
    /// <summary>
    /// 名前で軌道チャンネルを検索する。
    /// </summary>
    TrajectoryChannel* FindChannel(const std::string& channelName);

    /// <summary>
    /// 既定の攻撃設定と武器軌道を用意する。
    /// </summary>
    AttackData();

public: ///===Getter===///
    // インデックスで軌道チャンネルを取得
    TrajectoryChannel* GetChannel(int index);
    // インデックスで軌道チャンネルを取得
    const TrajectoryChannel* GetChannel(int index) const;
};