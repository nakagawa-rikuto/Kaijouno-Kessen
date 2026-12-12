///===Include===///
// 対応するヘッダー
#include "AttackData.h"

///-------------------------------------------///
/// インデックスで軌道チャンネルを取得
///-------------------------------------------///
TrajectoryChannel* AttackData::GetChannel(int index) {
    if (index < 0 || index >= static_cast<int>(trajectories.size())) return nullptr;
    return &trajectories[index];
}

///-------------------------------------------///
/// インデックスで軌道チャンネルを取得
///-------------------------------------------///
const TrajectoryChannel* AttackData::GetChannel(int index) const {
    if (index < 0 || index >= static_cast<int>(trajectories.size())) return nullptr;
    return &trajectories[index];
}

///-------------------------------------------///
/// コンストラクタ。
///-------------------------------------------///
TrajectoryChannel::TrajectoryChannel(const std::string& channelName, const Vector3& channelColor) : name(channelName), color(channelColor), enabled(true) {
    // 新しいチャンネルに始点を追加する。
    points.push_back({ Vector3{-8.0f, 0.0f, 0.0f}, Quaternion{0.0f, 0.0f, 0.0f, 1.0f}, 0.0f });
}

///-------------------------------------------///
/// 名前で軌道チャンネルを検索する。
///-------------------------------------------///
TrajectoryChannel* AttackData::FindChannel(const std::string& channelName) {
    for (auto& ch : trajectories) {
        if (ch.name == channelName) return &ch;
    }
    return nullptr;
}

///-------------------------------------------///
/// コンストラクタ。
///-------------------------------------------///
AttackData::AttackData()
        : attackName("NewAttack")
        , description("")
        , attackID(0)
        , activeDuration(0.4f)
        , comboWindowTime(1.0f)
        , cooldownTime(0.3f)
        , curveSegments(kDefaultBezierSegments)
        , weaponLength(kDefaultWeaponLength)
        , canComboToNext(false)
        , nextComboID(-1)
        , moveSpeedMultiplier(0.4f)
        , rootMotion(Vector3{ 0.0f, 0.0f, 0.0f })
        , showTrajectory(true) {

    // デフォルト軌道チャンネルを作成
    TrajectoryChannel weapon("Weapon", Vector3{ 1.0f, 0.0f, 0.0f });
    weapon.points.clear();
    weapon.points.push_back({ Vector3{-8.0f, 0.0f, 0.0f}, Quaternion{0.0f, 0.0f, 0.0f, 1.0f}, 0.0f });
    weapon.points.push_back({ Vector3{ 0.0f, 0.0f, 8.0f}, Quaternion{0.0f, 0.0f, 0.0f, 1.0f}, 0.5f });
    weapon.points.push_back({ Vector3{ 8.0f, 0.0f, 0.0f}, Quaternion{0.0f, 0.0f, 0.0f, 1.0f}, 1.0f });
    trajectories.push_back(weapon);
}
