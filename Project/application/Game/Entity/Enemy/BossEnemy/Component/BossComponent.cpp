///===Include===///
// 対応するヘッダー
#include "BossComponent.h"
// C++ 標準ライブラリ
#include <fstream>
#include <json.hpp>

#ifdef USE_IMGUI
// 外部ライブラリ・Windows SDK
#include <imgui.h>
// C++ 標準ライブラリ
#include <algorithm>
#include <limits>
#endif // USE_IMGUI

using json = nlohmann::json;

namespace {
	///-------------------------------------------///
	/// 長さ 3 の JSON 配列をベクトルとして読み込み、形式が合わない場合は既定値を使う
	///-------------------------------------------///
	Vector3 ReadVector3(const json& json, const Vector3& defaultValue) {
		// 配列のサイズが3であることを確認
		if (!json.is_array() || json.size() != 3) {
			return defaultValue;
		}

		return Vector3{ json[0].get<float>(), json[1].get<float>(), json[2].get<float>() };
	}

	///-------------------------------------------///
	/// 3 次元ベクトルを JSON 配列に変換する
	///-------------------------------------------///
	json WriteVector3(const Vector3& v) {
		return json::array({ v.x, v.y, v.z });
	}

	///-------------------------------------------///
	/// JSON に項目がある場合に、指定型へ変換して出力先に代入する
	///-------------------------------------------///
	template<typename T>
	void ReadValue(const json& json, const char* key, T& out) {
		if (json.contains(key)) {
			out = json.at(key).get<T>();
		}
	}
#ifdef USE_IMGUI
	///-------------------------------------------///
	/// 指定の下限を設定した数値編集用の ImGui コントロールを表示する
	///-------------------------------------------///
	bool DragPositive(const char* label, float& value, float min = 0.0f, const char* format = "%.2f") {
		return ImGui::DragFloat(label, &value, 0.05f, min, (std::numeric_limits<float>::max)(),
			format, ImGuiSliderFlags_AlwaysClamp);
	}
#endif // USE_IMGUI
}

///-------------------------------------------///
/// 移動、テレポート、被弾リアクションの設定値を表示する
///-------------------------------------------///
void BossComponent::Information(const Parameters& parameters) {
#ifdef USE_IMGUI
	// 移動
	if (ImGui::TreeNode("移動 (Move)")) {
		ImGui::Text("移動速度: %.2f", parameters.move.moveSpeed);
		ImGui::Text("回転速度: %.2f", parameters.move.rotationSpeed);
		ImGui::TreePop();
	}

	// テレポート
	if (ImGui::TreeNode("テレポート (Teleport)")) {
		ImGui::Text("向き補間速度: %.2f", parameters.teleport.rotationSpeed);
		ImGui::Text("SpinOut時間: %.2f秒", parameters.teleport.spinOutDuration);
		ImGui::Text("Warp時間: %.2f秒", parameters.teleport.warpDuration);
		ImGui::Text("SpinIn時間: %.2f秒", parameters.teleport.spinInDuration);
		ImGui::TreePop();
	}

	// ヒットリアクション
	if (ImGui::TreeNode("ヒットリアクション (HitReaction)")) {
		ImGui::Text("ノックバックの強さ: %.2f", parameters.hitReaction.knockBackForce);
		ImGui::Text("減速率: %.2f", parameters.hitReaction.slowdownFactor);
		ImGui::Text("減速持続時間: %.2f秒", parameters.hitReaction.slowdownDuration);
		ImGui::Text("透明度変化時間: %.2f秒", parameters.hitReaction.alphaDuration);
		ImGui::Text("ヒット時の透明度: %.2f", parameters.hitReaction.hitAlpha);
		ImGui::Text("点滅速度: %.2f", parameters.hitReaction.flashSpeed);
		ImGui::TreePop();
	}

#else
	(void)parameters;
#endif // USE_IMGUI
}

#ifdef USE_IMGUI
///-------------------------------------------///
/// 選択した攻撃の設定を編集する ImGui コントロールを表示する
///-------------------------------------------///
void BossComponent::EditAttackParameters(Attack selectedAttack, Parameters& parameters) {
	// 選択した攻撃に合わせて調整項目を表示する。
	switch (selectedAttack) {
	case Attack::Dive: {
		auto& attack = parameters.diveAttack;
		DragPositive("射程", parameters.attackRange.diveAttack);
		DragPositive("クールダウン", parameters.attackCooldown.diveAttack, 0.0f, "%.2f 秒");
		DragPositive("上昇時間", attack.shakeDuration, 0.0f, "%.2f 秒");
		DragPositive("震えの大きさ", attack.shakeAmplitude);
		DragPositive("上昇量", attack.riseHeight);
		DragPositive("落下時間", attack.fallDuration, 0.0f, "%.2f 秒");
		DragPositive("着地範囲半径", attack.impactRadius);
		ImGui::DragFloat("着地前傾角度（度）", &attack.strikeForwardPitch, 0.1f, 0.0f, 0.0f, "%.2f");
		DragPositive("着地叩きつけ時間", attack.strikeDuration, 0.0f, "%.2f 秒");
		DragPositive("叩きつけ後維持時間", attack.holdDownDuration, 0.0f, "%.2f 秒");
		DragPositive("戻り時間", attack.recoveryDuration, 0.0f, "%.2f 秒");
		DragPositive("復帰後の地上停止時間", attack.groundedPauseDuration, 0.0f, "%.2f 秒");
		ImGui::DragFloat3("武器オフセット", &attack.weaponOffset.x, 0.1f);
		break;
	}
	case Attack::DangerArea: {
		auto& attack = parameters.dangerAreaAttack;
		DragPositive("配置間隔", attack.placementInterval, 0.01f, "%.2f 秒");
		DragPositive("警告時間", attack.warningDuration, 0.01f, "%.2f 秒");
		DragPositive("各エリアの半径", attack.radius, 0.01f);
		DragPositive("プレイヤー中心の配置半径", attack.placementRadius);
		DragPositive("ステージ端までの距離", attack.stageHalfExtent, 0.01f);
		break;
	}
	case Attack::Missile: {
		auto& attack = parameters.missileAttack;
		DragPositive("射程", parameters.attackRange.missileAttack);
		DragPositive("クールダウン", parameters.attackCooldown.missileAttack, 0.0f, "%.2f 秒");
		ImGui::DragInt("弾数", &attack.bulletCount, 1.0f, 0, 256, "%d", ImGuiSliderFlags_AlwaysClamp);
		DragPositive("連射時間", attack.fireDuration, 0.1f, "%.2f 秒");
		DragPositive("飛行時間", attack.flightDuration, 0.1f, "%.2f 秒");
		DragPositive("着弾点の配置半径", attack.landingSpreadRadius, 0.05f);
		DragPositive("着弾範囲半径", attack.impactRadius);
		break;
	}
	case Attack::Rotate: {
		auto& attack = parameters.rotateAttack;
		DragPositive("射程", parameters.attackRange.rotateAttack);
		DragPositive("クールダウン", parameters.attackCooldown.rotateAttack, 0.0f, "%.2f 秒");
		DragPositive("溜め時間", attack.windUpDuration, 0.0f, "%.2f 秒");
		ImGui::DragFloat("回転角度（度）", &attack.strikeAngle, 0.1f, 0.0f, 0.0f, "%.2f");
		DragPositive("攻撃時間", attack.strikeDuration, 0.0f, "%.2f 秒");
		DragPositive("戻り時間", attack.recoveryDuration, 0.0f, "%.2f 秒");
		ImGui::DragFloat3("武器オフセット", &attack.weaponOffset.x, 0.1f);
		break;
	}
	case Attack::DownwardSwing: {
		auto& attack = parameters.downwardSwingAttack;
		DragPositive("射程", parameters.attackRange.downwardSwingAttack);
		DragPositive("クールダウン", parameters.attackCooldown.downwardSwingAttack, 0.0f, "%.2f 秒");
		ImGui::DragFloat("溜め前傾角度（度）", &attack.windUpPitch, 0.1f, 0.0f, 0.0f, "%.2f");
		DragPositive("溜め時間", attack.windUpDuration, 0.0f, "%.2f 秒");
		ImGui::DragFloat("振り下ろし前傾角度（度）", &attack.strikeForwardPitch, 0.1f, 0.0f, 0.0f, "%.2f");
		DragPositive("振り下ろし時間", attack.strikeDuration, 0.01f, "%.2f 秒");
		DragPositive("叩きつけ後維持時間", attack.holdDownDuration, 0.0f, "%.2f 秒");
		DragPositive("戻り時間", attack.recoveryDuration, 0.0f, "%.2f 秒");
		DragPositive("踏み込み距離", attack.strikeStepForward);
		ImGui::DragFloat3("武器オフセット", &attack.weaponOffset.x, 0.1f);
		break;
	}
	case Attack::ParabolicShot: {
		auto& attack = parameters.parabolicShotAttack;
		DragPositive("射程", parameters.attackRange.parabolicShot);
		DragPositive("クールダウン", parameters.attackCooldown.parabolicShot, 0.0f, "%.2f 秒");
		ImGui::DragFloat("発射角度（度）", &attack.launchAngle, 0.1f, 0.0f, 89.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		DragPositive("重力加速度", attack.gravity);
		DragPositive("弾の寿命", attack.lifeTime, 0.01f, "%.2f 秒");
		DragPositive("ロックオン時間", attack.trebleDuration, 0.0f, "%.2f 秒");
		DragPositive("ボス回転速度", attack.rotationSpeed);
		ImGui::Checkbox("地面との着弾判定", &attack.enableGroundHit);
		DragPositive("水平速度上限", attack.maxHorizontalSpeed);
		break;
	}
	case Attack::OrbitingOrbs: {
		auto& attack = parameters.orbitingAttack;
		DragPositive("射程", parameters.attackRange.orbitingOrbs);
		DragPositive("クールダウン", parameters.attackCooldown.orbitingOrbs, 0.0f, "%.2f 秒");
		ImGui::DragInt("弾数", &attack.bulletCount, 1.0f, 0, 256, "%d", ImGuiSliderFlags_AlwaysClamp);
		DragPositive("周回半径", attack.orbitRadius);
		ImGui::DragFloat("周回速度", &attack.orbitSpeed, 0.1f, 0.0f, 0.0f, "%.2f");
		ImGui::DragFloat("周回の高さ", &attack.orbitHeight, 0.1f, 0.0f, 0.0f, "%.2f");
		DragPositive("寿命", attack.lifeTime, 0.01f, "%.2f 秒");
		ImGui::DragFloat("開始角度（度）", &attack.initialAngle, 0.1f, 0.0f, 0.0f, "%.2f");
		break;
	}
	case Attack::JumpSmash: {
		auto& attack = parameters.jumpSmashAttack;
		auto& minRange = parameters.attackRange.jumpSmashMin;
		auto& maxRange = parameters.attackRange.jumpSmashMax;
		if (DragPositive("最小射程", minRange, 0.01f)) {
			maxRange = (std::max)(minRange, maxRange);
		}
		if (DragPositive("最大射程", maxRange, 0.01f)) {
			minRange = (std::min)(minRange, maxRange);
		}
		attack.minDistance = minRange;
		attack.maxDistance = maxRange;
		ImGui::DragFloat("跳躍前屈み前傾角度（度）", &attack.leapWindUpCrouchPitch, 0.1f, 0.0f, 0.0f, "%.2f");
		DragPositive("跳躍前溜め時間", attack.leapWindUpDuration, 0.0f, "%.2f 秒");
		DragPositive("飛行時間", attack.leapDuration, 0.01f, "%.2f 秒");
		DragPositive("飛行放物線の頂点高さ", attack.leapArcHeight);
		ImGui::DragFloat("上昇時前傾角度（度）", &attack.leapAscentPitch, 0.1f, 0.0f, 0.0f, "%.2f");
		ImGui::DragFloat("降下時仰け反り角度（度）", &attack.leapDescentPitch, 0.1f, 0.0f, 0.0f, "%.2f");
		ImGui::DragFloat("着地前傾角度（度）", &attack.strikeForwardPitch, 0.1f, 0.0f, 0.0f, "%.2f");
		DragPositive("着地叩きつけ時間", attack.strikeDuration, 0.0f, "%.2f 秒");
		DragPositive("叩きつけ後維持時間", attack.holdDownDuration, 0.0f, "%.2f 秒");
		DragPositive("戻り時間", attack.recoveryDuration, 0.0f, "%.2f 秒");
		ImGui::DragFloat3("武器オフセット", &attack.weaponOffset.x, 0.1f);
		DragPositive("クールダウン", parameters.attackCooldown.jumpSmashAttack, 0.0f, "%.2f 秒");
		break;
	}
	}
}
#endif // USE_IMGUI

///-------------------------------------------///
/// JSON を読み込み、存在する項目をボスの設定に反映する
///-------------------------------------------///
bool BossComponent::LoadFromJson(const std::string& filePath, Parameters& parameters) {
	// 設定ファイルを開き、読み込める形式か確認する。
	std::ifstream ifs(filePath);
	if (!ifs.is_open()) {
		// ファイルが存在しない場合はデフォルト値のまま何もしない
		return false;
	}

	json j;
	try {
		ifs >> j;
	} catch (const json::parse_error&) {
		// パースに失敗した場合もデフォルト値のまま何もしない
		return false;
	}

	// 攻撃の射程
	if (j.contains("attackRange")) {
		const json& r = j.at("attackRange");
		ReadValue(r, "rotateAttack", parameters.attackRange.rotateAttack);
		ReadValue(r, "downwardSwingAttack", parameters.attackRange.downwardSwingAttack);
		ReadValue(r, "jumpSmashMin", parameters.attackRange.jumpSmashMin);
		ReadValue(r, "jumpSmashMax", parameters.attackRange.jumpSmashMax);
		ReadValue(r, "diveAttack", parameters.attackRange.diveAttack);
		ReadValue(r, "missileAttack", parameters.attackRange.missileAttack);
		ReadValue(r, "orbitingOrbs", parameters.attackRange.orbitingOrbs);
		ReadValue(r, "parabolicShot", parameters.attackRange.parabolicShot);
	}

	// 攻撃のクールダウン
	if (j.contains("attackCooldown")) {
		const json& c = j.at("attackCooldown");
		ReadValue(c, "rotateAttack", parameters.attackCooldown.rotateAttack);
		ReadValue(c, "downwardSwingAttack", parameters.attackCooldown.downwardSwingAttack);
		ReadValue(c, "jumpSmashAttack", parameters.attackCooldown.jumpSmashAttack);
		ReadValue(c, "diveAttack", parameters.attackCooldown.diveAttack);
		ReadValue(c, "missileAttack", parameters.attackCooldown.missileAttack);
		ReadValue(c, "orbitingOrbs", parameters.attackCooldown.orbitingOrbs);
		ReadValue(c, "parabolicShot", parameters.attackCooldown.parabolicShot);
	}

	// 移動
	if (j.contains("move")) {
		const json& m = j.at("move");
		ReadValue(m, "moveSpeed", parameters.move.moveSpeed);
		ReadValue(m, "rotationSpeed", parameters.move.rotationSpeed);
	}

	// テレポートの向き補間と演出時間を読み込む。
	if (j.contains("teleport")) {
		const json& t = j.at("teleport");
		ReadValue(t, "rotationSpeed", parameters.teleport.rotationSpeed);
		ReadValue(t, "spinOutDuration", parameters.teleport.spinOutDuration);
		ReadValue(t, "warpDuration", parameters.teleport.warpDuration);
		ReadValue(t, "spinInDuration", parameters.teleport.spinInDuration);
	}

	// ヒットリアクション
	if (j.contains("hitReaction")) {
		const json& h = j.at("hitReaction");
		ReadValue(h, "knockBackForce", parameters.hitReaction.knockBackForce);
		ReadValue(h, "slowdownFactor", parameters.hitReaction.slowdownFactor);
		ReadValue(h, "slowdownDuration", parameters.hitReaction.slowdownDuration);
		ReadValue(h, "alphaDuration", parameters.hitReaction.alphaDuration);
		ReadValue(h, "hitAlpha", parameters.hitReaction.hitAlpha);
		ReadValue(h, "flashSpeed", parameters.hitReaction.flashSpeed);
	}

	// 近距離攻撃
	if (j.contains("rotateAttack")) {
		const json& a = j.at("rotateAttack");
		ReadValue(a, "windUpDuration", parameters.rotateAttack.windUpDuration);
		ReadValue(a, "strikeAngle", parameters.rotateAttack.strikeAngle);
		ReadValue(a, "strikeDuration", parameters.rotateAttack.strikeDuration);
		ReadValue(a, "recoveryDuration", parameters.rotateAttack.recoveryDuration);
		if (a.contains("weaponOffset")) {
			parameters.rotateAttack.weaponOffset = ReadVector3(a.at("weaponOffset"), parameters.rotateAttack.weaponOffset);
		}
	}

	if (j.contains("downwardSwingAttack")) {
		const json& a = j.at("downwardSwingAttack");
		ReadValue(a, "windUpPitch", parameters.downwardSwingAttack.windUpPitch);
		ReadValue(a, "windUpDuration", parameters.downwardSwingAttack.windUpDuration);
		ReadValue(a, "strikeForwardPitch", parameters.downwardSwingAttack.strikeForwardPitch);
		ReadValue(a, "strikeDuration", parameters.downwardSwingAttack.strikeDuration);
		ReadValue(a, "holdDownDuration", parameters.downwardSwingAttack.holdDownDuration);
		ReadValue(a, "recoveryDuration", parameters.downwardSwingAttack.recoveryDuration);
		ReadValue(a, "strikeStepForward", parameters.downwardSwingAttack.strikeStepForward);
		if (a.contains("weaponOffset")) {
			parameters.downwardSwingAttack.weaponOffset = ReadVector3(a.at("weaponOffset"), parameters.downwardSwingAttack.weaponOffset);
		}
	}

	if (j.contains("jumpSmashAttack")) {
		const json& a = j.at("jumpSmashAttack");
		ReadValue(a, "minDistance", parameters.jumpSmashAttack.minDistance);
		ReadValue(a, "maxDistance", parameters.jumpSmashAttack.maxDistance);
		ReadValue(a, "leapWindUpCrouchPitch", parameters.jumpSmashAttack.leapWindUpCrouchPitch);
		ReadValue(a, "leapWindUpDuration", parameters.jumpSmashAttack.leapWindUpDuration);
		ReadValue(a, "leapDuration", parameters.jumpSmashAttack.leapDuration);
		ReadValue(a, "leapArcHeight", parameters.jumpSmashAttack.leapArcHeight);
		ReadValue(a, "leapAscentPitch", parameters.jumpSmashAttack.leapAscentPitch);
		ReadValue(a, "leapDescentPitch", parameters.jumpSmashAttack.leapDescentPitch);
		ReadValue(a, "strikeForwardPitch", parameters.jumpSmashAttack.strikeForwardPitch);
		ReadValue(a, "strikeDuration", parameters.jumpSmashAttack.strikeDuration);
		ReadValue(a, "holdDownDuration", parameters.jumpSmashAttack.holdDownDuration);
		ReadValue(a, "recoveryDuration", parameters.jumpSmashAttack.recoveryDuration);
		if (a.contains("weaponOffset")) {
			parameters.jumpSmashAttack.weaponOffset = ReadVector3(a.at("weaponOffset"), parameters.jumpSmashAttack.weaponOffset);
		}
	}

	if (j.contains("diveAttack")) {
		const json& a = j.at("diveAttack");
		ReadValue(a, "shakeDuration", parameters.diveAttack.shakeDuration);
		ReadValue(a, "shakeAmplitude", parameters.diveAttack.shakeAmplitude);
		ReadValue(a, "riseHeight", parameters.diveAttack.riseHeight);
		ReadValue(a, "fallDuration", parameters.diveAttack.fallDuration);
		ReadValue(a, "impactRadius", parameters.diveAttack.impactRadius);
		ReadValue(a, "strikeForwardPitch", parameters.diveAttack.strikeForwardPitch);
		ReadValue(a, "strikeDuration", parameters.diveAttack.strikeDuration);
		ReadValue(a, "holdDownDuration", parameters.diveAttack.holdDownDuration);
		ReadValue(a, "recoveryDuration", parameters.diveAttack.recoveryDuration);
		ReadValue(a, "groundedPauseDuration", parameters.diveAttack.groundedPauseDuration);
		if (a.contains("weaponOffset")) {
			parameters.diveAttack.weaponOffset = ReadVector3(a.at("weaponOffset"), parameters.diveAttack.weaponOffset);
		}
	}

	// 地上戦への移行時に使う危険範囲の設定を読み込む。
	if (j.contains("dangerAreaAttack")) {
		const json& a = j.at("dangerAreaAttack");
		ReadValue(a, "warningDuration", parameters.dangerAreaAttack.warningDuration);
		ReadValue(a, "placementInterval", parameters.dangerAreaAttack.placementInterval);
		ReadValue(a, "placementRadius", parameters.dangerAreaAttack.placementRadius);
		ReadValue(a, "radius", parameters.dangerAreaAttack.radius);
		ReadValue(a, "stageHalfExtent", parameters.dangerAreaAttack.stageHalfExtent);
	}

	// ミサイルの発射・飛行・着弾範囲の設定を読み込む。
	if (j.contains("missileAttack")) {
		const json& a = j.at("missileAttack");
		ReadValue(a, "bulletCount", parameters.missileAttack.bulletCount);
		ReadValue(a, "fireDuration", parameters.missileAttack.fireDuration);
		ReadValue(a, "flightDuration", parameters.missileAttack.flightDuration);
		ReadValue(a, "landingSpreadRadius", parameters.missileAttack.landingSpreadRadius);
		ReadValue(a, "impactRadius", parameters.missileAttack.impactRadius);
	}

	// 遠距離攻撃
	if (j.contains("orbitingAttack")) {
		const json& a = j.at("orbitingAttack");
		ReadValue(a, "bulletCount", parameters.orbitingAttack.bulletCount);
		ReadValue(a, "orbitRadius", parameters.orbitingAttack.orbitRadius);
		ReadValue(a, "orbitSpeed", parameters.orbitingAttack.orbitSpeed);
		ReadValue(a, "orbitHeight", parameters.orbitingAttack.orbitHeight);
		ReadValue(a, "lifeTime", parameters.orbitingAttack.lifeTime);
		ReadValue(a, "initialAngle", parameters.orbitingAttack.initialAngle);
	}

	if (j.contains("parabolicShotAttack")) {
		const json& a = j.at("parabolicShotAttack");
		ReadValue(a, "launchAngle", parameters.parabolicShotAttack.launchAngle);
		ReadValue(a, "gravity", parameters.parabolicShotAttack.gravity);
		ReadValue(a, "lifeTime", parameters.parabolicShotAttack.lifeTime);
		ReadValue(a, "trebleDuration", parameters.parabolicShotAttack.trebleDuration);
		ReadValue(a, "rotationSpeed", parameters.parabolicShotAttack.rotationSpeed);
		ReadValue(a, "enableGroundHit", parameters.parabolicShotAttack.enableGroundHit);
		ReadValue(a, "maxHorizontalSpeed", parameters.parabolicShotAttack.maxHorizontalSpeed);
	}

	return true;
}

///-------------------------------------------///
/// ボスの行動パラメータを JSON に変換し、指定ファイルに書き込む
///-------------------------------------------///
bool BossComponent::SaveToJson(const std::string& filePath, const Parameters& parameters) {
	json j;

	// 各攻撃の射程を JSON にまとめる。
	j["attackRange"] = {
		{ "rotateAttack", parameters.attackRange.rotateAttack },
		{ "downwardSwingAttack", parameters.attackRange.downwardSwingAttack },
		{ "jumpSmashMin", parameters.attackRange.jumpSmashMin },
		{ "jumpSmashMax", parameters.attackRange.jumpSmashMax },
		{ "diveAttack", parameters.attackRange.diveAttack },
		{ "missileAttack", parameters.attackRange.missileAttack },
		{ "orbitingOrbs", parameters.attackRange.orbitingOrbs },
		{ "parabolicShot", parameters.attackRange.parabolicShot },
	};

	// 攻撃ごとのクールダウンを JSON にまとめる。
	j["attackCooldown"] = {
		{ "rotateAttack", parameters.attackCooldown.rotateAttack },
		{ "downwardSwingAttack", parameters.attackCooldown.downwardSwingAttack },
		{ "jumpSmashAttack", parameters.attackCooldown.jumpSmashAttack },
		{ "diveAttack", parameters.attackCooldown.diveAttack },
		{ "missileAttack", parameters.attackCooldown.missileAttack },
		{ "orbitingOrbs", parameters.attackCooldown.orbitingOrbs },
		{ "parabolicShot", parameters.attackCooldown.parabolicShot },
	};

	// 移動・テレポート・被弾リアクションの設定をまとめる。
	j["move"] = {
		{ "moveSpeed", parameters.move.moveSpeed },
		{ "rotationSpeed", parameters.move.rotationSpeed },
	};

	j["teleport"] = {
		{ "rotationSpeed", parameters.teleport.rotationSpeed },
		{ "spinOutDuration", parameters.teleport.spinOutDuration },
		{ "warpDuration", parameters.teleport.warpDuration },
		{ "spinInDuration", parameters.teleport.spinInDuration },
	};

	j["hitReaction"] = {
		{ "knockBackForce", parameters.hitReaction.knockBackForce },
		{ "slowdownFactor", parameters.hitReaction.slowdownFactor },
		{ "slowdownDuration", parameters.hitReaction.slowdownDuration },
		{ "alphaDuration", parameters.hitReaction.alphaDuration },
		{ "hitAlpha", parameters.hitReaction.hitAlpha },
		{ "flashSpeed", parameters.hitReaction.flashSpeed },
	};

	// 回転、振り下ろし、ジャンプ、ダイブの設定をまとめる。
	j["rotateAttack"] = {
		{ "windUpDuration", parameters.rotateAttack.windUpDuration },
		{ "strikeAngle", parameters.rotateAttack.strikeAngle },
		{ "strikeDuration", parameters.rotateAttack.strikeDuration },
		{ "recoveryDuration", parameters.rotateAttack.recoveryDuration },
		{ "weaponOffset", WriteVector3(parameters.rotateAttack.weaponOffset) },
	};

	j["downwardSwingAttack"] = {
		{ "windUpPitch", parameters.downwardSwingAttack.windUpPitch },
		{ "windUpDuration", parameters.downwardSwingAttack.windUpDuration },
		{ "strikeForwardPitch", parameters.downwardSwingAttack.strikeForwardPitch },
		{ "strikeDuration", parameters.downwardSwingAttack.strikeDuration },
		{ "holdDownDuration", parameters.downwardSwingAttack.holdDownDuration },
		{ "recoveryDuration", parameters.downwardSwingAttack.recoveryDuration },
		{ "strikeStepForward", parameters.downwardSwingAttack.strikeStepForward },
		{ "weaponOffset", WriteVector3(parameters.downwardSwingAttack.weaponOffset) },
	};

	j["jumpSmashAttack"] = {
		{ "minDistance", parameters.jumpSmashAttack.minDistance },
		{ "maxDistance", parameters.jumpSmashAttack.maxDistance },
		{ "leapWindUpCrouchPitch", parameters.jumpSmashAttack.leapWindUpCrouchPitch },
		{ "leapWindUpDuration", parameters.jumpSmashAttack.leapWindUpDuration },
		{ "leapDuration", parameters.jumpSmashAttack.leapDuration },
		{ "leapArcHeight", parameters.jumpSmashAttack.leapArcHeight },
		{ "leapAscentPitch", parameters.jumpSmashAttack.leapAscentPitch },
		{ "leapDescentPitch", parameters.jumpSmashAttack.leapDescentPitch },
		{ "strikeForwardPitch", parameters.jumpSmashAttack.strikeForwardPitch },
		{ "strikeDuration", parameters.jumpSmashAttack.strikeDuration },
		{ "holdDownDuration", parameters.jumpSmashAttack.holdDownDuration },
		{ "recoveryDuration", parameters.jumpSmashAttack.recoveryDuration },
		{ "weaponOffset", WriteVector3(parameters.jumpSmashAttack.weaponOffset) },
	};

	j["diveAttack"] = {
		{ "shakeDuration", parameters.diveAttack.shakeDuration },
		{ "shakeAmplitude", parameters.diveAttack.shakeAmplitude },
		{ "riseHeight", parameters.diveAttack.riseHeight },
		{ "fallDuration", parameters.diveAttack.fallDuration },
		{ "impactRadius", parameters.diveAttack.impactRadius },
		{ "strikeForwardPitch", parameters.diveAttack.strikeForwardPitch },
		{ "strikeDuration", parameters.diveAttack.strikeDuration },
		{ "holdDownDuration", parameters.diveAttack.holdDownDuration },
		{ "recoveryDuration", parameters.diveAttack.recoveryDuration },
		{ "groundedPauseDuration", parameters.diveAttack.groundedPauseDuration },
		{ "weaponOffset", WriteVector3(parameters.diveAttack.weaponOffset) },
	};

	// 地上戦への移行攻撃と遠距離攻撃の設定をまとめる。
	j["dangerAreaAttack"] = {
		{ "warningDuration", parameters.dangerAreaAttack.warningDuration },
		{ "placementInterval", parameters.dangerAreaAttack.placementInterval },
		{ "placementRadius", parameters.dangerAreaAttack.placementRadius },
		{ "radius", parameters.dangerAreaAttack.radius },
		{ "stageHalfExtent", parameters.dangerAreaAttack.stageHalfExtent },
	};
	j["missileAttack"] = {
		{ "bulletCount", parameters.missileAttack.bulletCount },
		{ "fireDuration", parameters.missileAttack.fireDuration },
		{ "flightDuration", parameters.missileAttack.flightDuration },
		{ "landingSpreadRadius", parameters.missileAttack.landingSpreadRadius },
		{ "impactRadius", parameters.missileAttack.impactRadius },
	};

	j["orbitingAttack"] = {
		{ "bulletCount", parameters.orbitingAttack.bulletCount },
		{ "orbitRadius", parameters.orbitingAttack.orbitRadius },
		{ "orbitSpeed", parameters.orbitingAttack.orbitSpeed },
		{ "orbitHeight", parameters.orbitingAttack.orbitHeight },
		{ "lifeTime", parameters.orbitingAttack.lifeTime },
		{ "initialAngle", parameters.orbitingAttack.initialAngle },
	};

	j["parabolicShotAttack"] = {
		{ "launchAngle", parameters.parabolicShotAttack.launchAngle },
		{ "gravity", parameters.parabolicShotAttack.gravity },
		{ "lifeTime", parameters.parabolicShotAttack.lifeTime },
		{ "trebleDuration", parameters.parabolicShotAttack.trebleDuration },
		{ "rotationSpeed", parameters.parabolicShotAttack.rotationSpeed },
		{ "enableGroundHit", parameters.parabolicShotAttack.enableGroundHit },
		{ "maxHorizontalSpeed", parameters.parabolicShotAttack.maxHorizontalSpeed },
	};

	// 保存先のファイルを開き、整形した JSON を書き出す。
	std::ofstream ofs(filePath);
	if (!ofs.is_open()) {
		return false;
	}
	ofs << j.dump(4);
	return true;
}
