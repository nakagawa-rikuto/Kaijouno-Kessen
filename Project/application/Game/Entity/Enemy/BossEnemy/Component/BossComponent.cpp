#include "BossComponent.h"
#include <fstream>
#include <json.hpp>

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

using json = nlohmann::json;

namespace {
	///-------------------------------------------/// 
	/// JSONからVector3を読み込む 
	///-------------------------------------------///
	Vector3 ReadVector3(const json& json, const Vector3& defaultValue) {
		// 配列のサイズが3であることを確認
		if (!json.is_array() || json.size() != 3) {
			return defaultValue;
		}

		return Vector3{ json[0].get<float>(), json[1].get<float>(), json[2].get<float>() };
	}

	///-------------------------------------------/// 
	/// Vector3をJSONに書き込む 
	///-------------------------------------------///
	json WriteVector3(const Vector3& v) {
		return json::array({ v.x, v.y, v.z });
	}

	///-------------------------------------------/// 
	/// JSONから値を読み込む 
	///-------------------------------------------///
	template<typename T>
	void ReadValue(const json& json, const char* key, T& out) {
		if (json.contains(key)) {
			out = json.at(key).get<T>();
		}
	}
#ifdef USE_IMGUI
	///-------------------------------------------/// 
	/// Vector3をImGui上に1行で表示する
	///-------------------------------------------///
	void ShowVector3(const char* label, const Vector3& v) {
		ImGui::Text("%s: (%.2f, %.2f, %.2f)", label, v.x, v.y, v.z);
	}
#endif // USE_IMGUI
}

///-------------------------------------------/// 
/// ImGui情報の表示
///-------------------------------------------///
void BossComponent::Information(const Parameters& parameters) {
	parameters;
#ifdef USE_IMGUI
	// ===攻撃の射程=== //
	if (ImGui::TreeNode("攻撃の射程")) {
		ImGui::Text("回転攻撃: %.2f", parameters.attackRange.rotateAttack);
		ImGui::Text("振り下ろし攻撃: %.2f", parameters.attackRange.downwardSwingAttack);
		ImGui::Text("ジャンプ叩きつけ攻撃(最小): %.2f", parameters.attackRange.jumpSmashMin);
		ImGui::Text("ジャンプ叩きつけ攻撃(最大): %.2f", parameters.attackRange.jumpSmashMax);
		ImGui::Text("ダイブ攻撃: %.2f", parameters.attackRange.diveAttack);
		ImGui::Text("ミサイル攻撃: %.2f", parameters.attackRange.missileAttack);
		ImGui::Text("周回攻撃: %.2f", parameters.attackRange.orbitingOrbs);
		ImGui::Text("放物線攻撃: %.2f", parameters.attackRange.parabolicShot);
		ImGui::TreePop();
	}

	// ===攻撃のクールダウン=== //
	if (ImGui::TreeNode("攻撃のクールダウン")) {
		ImGui::Text("回転攻撃: %.2f秒", parameters.attackCooldown.rotateAttack);
		ImGui::Text("振り下ろし攻撃: %.2f秒", parameters.attackCooldown.downwardSwingAttack);
		ImGui::Text("ジャンプ叩きつけ攻撃: %.2f秒", parameters.attackCooldown.jumpSmashAttack);
		ImGui::Text("ダイブ攻撃: %.2f秒", parameters.attackCooldown.diveAttack);
		ImGui::Text("危険エリア攻撃: %.2f秒", parameters.attackCooldown.dangerAreaAttack);
		ImGui::Text("ミサイル攻撃: %.2f秒", parameters.attackCooldown.missileAttack);
		ImGui::Text("周回攻撃: %.2f秒", parameters.attackCooldown.orbitingOrbs);
		ImGui::Text("放物線攻撃: %.2f秒", parameters.attackCooldown.parabolicShot);
		ImGui::TreePop();
	}

	// ===移動=== //
	if (ImGui::TreeNode("移動 (Move)")) {
		ImGui::Text("移動速度: %.2f", parameters.move.moveSpeed);
		ImGui::Text("回転速度: %.2f", parameters.move.rotationSpeed);
		ImGui::TreePop();
	}

	// ===テレポート=== //
	if (ImGui::TreeNode("テレポート (Teleport)")) {
		ImGui::Text("向き補間速度: %.2f", parameters.teleport.rotationSpeed);
		ImGui::Text("SpinOut時間: %.2f秒", parameters.teleport.spinOutDuration);
		ImGui::Text("Warp時間: %.2f秒", parameters.teleport.warpDuration);
		ImGui::Text("SpinIn時間: %.2f秒", parameters.teleport.spinInDuration);
		ImGui::TreePop();
	}

	// ===ヒットリアクション=== //
	if (ImGui::TreeNode("ヒットリアクション (HitReaction)")) {
		ImGui::Text("ノックバックの強さ: %.2f", parameters.hitReaction.knockBackForce);
		ImGui::Text("減速率: %.2f", parameters.hitReaction.slowdownFactor);
		ImGui::Text("減速持続時間: %.2f秒", parameters.hitReaction.slowdownDuration);
		ImGui::Text("透明度変化時間: %.2f秒", parameters.hitReaction.alphaDuration);
		ImGui::Text("ヒット時の透明度: %.2f", parameters.hitReaction.hitAlpha);
		ImGui::Text("点滅速度: %.2f", parameters.hitReaction.flashSpeed);
		ImGui::TreePop();
	}

	// ===近距離攻撃=== //
	if (ImGui::TreeNode("近距離攻撃")) {
		if (ImGui::TreeNode("回転攻撃 (RotateAttack)")) {
			ImGui::Text("溜め時間: %.2f秒", parameters.rotateAttack.windUpDuration);
			ImGui::Text("回転角度: %.2f度", parameters.rotateAttack.strikeAngle);
			ImGui::Text("攻撃時間: %.2f秒", parameters.rotateAttack.strikeDuration);
			ImGui::Text("戻り時間: %.2f秒", parameters.rotateAttack.recoveryDuration);
			ShowVector3("武器オフセット", parameters.rotateAttack.weaponOffset);
			ImGui::TreePop();
		}
		if (ImGui::TreeNode("振り下ろし攻撃 (DownwardSwingAttack)")) {
			ImGui::Text("タメ前傾角度: %.2f度", parameters.downwardSwingAttack.windUpPitch);
			ImGui::Text("タメ時間: %.2f秒", parameters.downwardSwingAttack.windUpDuration);
			ImGui::Text("振り下ろし前傾角度: %.2f度", parameters.downwardSwingAttack.strikeForwardPitch);
			ImGui::Text("振り下ろし時間: %.2f秒", parameters.downwardSwingAttack.strikeDuration);
			ImGui::Text("叩きつけ後維持時間: %.2f秒", parameters.downwardSwingAttack.holdDownDuration);
			ImGui::Text("戻り時間: %.2f秒", parameters.downwardSwingAttack.recoveryDuration);
			ImGui::Text("Strike中の踏み込み距離: %.2f", parameters.downwardSwingAttack.strikeStepForward);
			ShowVector3("武器オフセット", parameters.downwardSwingAttack.weaponOffset);
			ImGui::TreePop();
		}
		if (ImGui::TreeNode("ジャンプ叩きつけ攻撃 (JumpSmashAttack)")) {
			ImGui::Text("最小距離: %.2f", parameters.jumpSmashAttack.minDistance);
			ImGui::Text("最大距離: %.2f", parameters.jumpSmashAttack.maxDistance);
			ImGui::Text("跳躍前屈み前傾角度: %.2f度", parameters.jumpSmashAttack.leapWindUpCrouchPitch);
			ImGui::Text("跳躍前溜め時間: %.2f秒", parameters.jumpSmashAttack.leapWindUpDuration);
			ImGui::Text("飛行時間: %.2f秒", parameters.jumpSmashAttack.leapDuration);
			ImGui::Text("飛行放物線の頂点高さ: %.2f", parameters.jumpSmashAttack.leapArcHeight);
			ImGui::Text("上昇時前傾角度: %.2f度", parameters.jumpSmashAttack.leapAscentPitch);
			ImGui::Text("降下時仰け反り角度: %.2f度", parameters.jumpSmashAttack.leapDescentPitch);
			ImGui::Text("着地前傾角度: %.2f度", parameters.jumpSmashAttack.strikeForwardPitch);
			ImGui::Text("着地叩きつけ時間: %.2f秒", parameters.jumpSmashAttack.strikeDuration);
			ImGui::Text("叩きつけ後維持時間: %.2f秒", parameters.jumpSmashAttack.holdDownDuration);
			ImGui::Text("戻り時間: %.2f秒", parameters.jumpSmashAttack.recoveryDuration);
			ShowVector3("武器オフセット", parameters.jumpSmashAttack.weaponOffset);
			ImGui::TreePop();
		}
		if (ImGui::TreeNode("ダイブ攻撃 (DiveAttack)")) {
			ImGui::Text("上昇時間: %.2f秒", parameters.diveAttack.shakeDuration);
			ImGui::Text("震えの大きさ: %.2f", parameters.diveAttack.shakeAmplitude);
			ImGui::Text("上昇量: %.2f", parameters.diveAttack.riseHeight);
			ImGui::Text("落下時間: %.2f秒", parameters.diveAttack.fallDuration);
			ImGui::Text("着地範囲半径: %.2f", parameters.diveAttack.impactRadius);
			ImGui::Text("着地前傾角度: %.2f度", parameters.diveAttack.strikeForwardPitch);
			ImGui::Text("着地叩きつけ時間: %.2f秒", parameters.diveAttack.strikeDuration);
			ImGui::Text("叩きつけ後維持時間: %.2f秒", parameters.diveAttack.holdDownDuration);
			ImGui::Text("戻り時間: %.2f秒", parameters.diveAttack.recoveryDuration);
			ShowVector3("武器オフセット", parameters.diveAttack.weaponOffset);
			ImGui::TreePop();
		}
		if (ImGui::TreeNode("危険エリア攻撃")) {
			ImGui::Text("警告時間: %.2f秒", parameters.dangerAreaAttack.warningDuration);
			ImGui::Text("範囲半径: %.2f", parameters.dangerAreaAttack.radius);
			ImGui::Text("配置範囲半径: %.2f", parameters.dangerAreaAttack.stageHalfExtent);
			ImGui::TreePop();
		}
		if (ImGui::TreeNode("ミサイル攻撃")) {
			ImGui::Text("弾の数: %d", parameters.missileAttack.bulletCount);
			ImGui::Text("飛行時間: %.2f秒", parameters.missileAttack.flightDuration);
			ImGui::Text("着弾点の配置半径: %.2f", parameters.missileAttack.landingSpreadRadius);
			ImGui::Text("着弾範囲半径: %.2f", parameters.missileAttack.impactRadius);
			ImGui::Text("着弾範囲の持続時間: %.2f秒", parameters.missileAttack.impactDuration);
			ImGui::TreePop();
		}
		ImGui::TreePop();
	}

	// ===遠距離攻撃=== //
	if (ImGui::TreeNode("遠距離攻撃")) {
		if (ImGui::TreeNode("周回攻撃 (OrbitingAttack)")) {
			ImGui::Text("弾の数: %d", parameters.orbitingAttack.bulletCount);
			ImGui::Text("周回半径: %.2f", parameters.orbitingAttack.orbitRadius);
			ImGui::Text("周回速度: %.2f", parameters.orbitingAttack.orbitSpeed);
			ImGui::Text("周回の高さ: %.2f", parameters.orbitingAttack.orbitHeight);
			ImGui::Text("寿命: %.2f秒", parameters.orbitingAttack.lifeTime);
			ImGui::Text("開始角度: %.2f度", parameters.orbitingAttack.initialAngle);
			ImGui::TreePop();
		}
		if (ImGui::TreeNode("放物線攻撃 (ParabolicShotAttack)")) {
			ImGui::Text("発射角度: %.2f度", parameters.parabolicShotAttack.launchAngle);
			ImGui::Text("重力加速度: %.2f", parameters.parabolicShotAttack.gravity);
			ImGui::Text("寿命: %.2f秒", parameters.parabolicShotAttack.lifeTime);
			ImGui::Text("三段階変化時間: %.2f秒", parameters.parabolicShotAttack.trebleDuration);
			ImGui::Text("Boss回転速度: %.2f", parameters.parabolicShotAttack.rotationSpeed);
			ImGui::Text("地面ヒット有効: %s", parameters.parabolicShotAttack.enableGroundHit ? "true" : "false");
			ImGui::Text("水平速度上限: %.2f", parameters.parabolicShotAttack.maxHorizontalSpeed);
			ImGui::TreePop();
		}
		ImGui::TreePop();
	}
#endif // USE_IMGUI
}

///-------------------------------------------/// 
/// JSONの読み込み
///-------------------------------------------///
bool BossComponent::LoadFromJson(const std::string& filePath, Parameters& parameters) {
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

	/// ===攻撃の射程=== ///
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

	/// ===攻撃のクールダウン=== ///
	if (j.contains("attackCooldown")) {
		const json& c = j.at("attackCooldown");
		ReadValue(c, "rotateAttack", parameters.attackCooldown.rotateAttack);
		ReadValue(c, "downwardSwingAttack", parameters.attackCooldown.downwardSwingAttack);
		ReadValue(c, "jumpSmashAttack", parameters.attackCooldown.jumpSmashAttack);
		ReadValue(c, "diveAttack", parameters.attackCooldown.diveAttack);
		ReadValue(c, "dangerAreaAttack", parameters.attackCooldown.dangerAreaAttack);
		ReadValue(c, "missileAttack", parameters.attackCooldown.missileAttack);
		ReadValue(c, "orbitingOrbs", parameters.attackCooldown.orbitingOrbs);
		ReadValue(c, "parabolicShot", parameters.attackCooldown.parabolicShot);
	}

	/// ===移動=== ///
	if (j.contains("move")) {
		const json& m = j.at("move");
		ReadValue(m, "moveSpeed", parameters.move.moveSpeed);
		ReadValue(m, "rotationSpeed", parameters.move.rotationSpeed);
	}
	if (j.contains("teleport")) {
		const json& t = j.at("teleport");
		ReadValue(t, "rotationSpeed", parameters.teleport.rotationSpeed);
		ReadValue(t, "spinOutDuration", parameters.teleport.spinOutDuration);
		ReadValue(t, "warpDuration", parameters.teleport.warpDuration);
		ReadValue(t, "spinInDuration", parameters.teleport.spinInDuration);
	}

	/// ===ヒットリアクション=== ///
	if (j.contains("hitReaction")) {
		const json& h = j.at("hitReaction");
		ReadValue(h, "knockBackForce", parameters.hitReaction.knockBackForce);
		ReadValue(h, "slowdownFactor", parameters.hitReaction.slowdownFactor);
		ReadValue(h, "slowdownDuration", parameters.hitReaction.slowdownDuration);
		ReadValue(h, "alphaDuration", parameters.hitReaction.alphaDuration);
		ReadValue(h, "hitAlpha", parameters.hitReaction.hitAlpha);
		ReadValue(h, "flashSpeed", parameters.hitReaction.flashSpeed);
	}

	/// ===近距離攻撃=== ///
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
		if (a.contains("weaponOffset")) {
			parameters.diveAttack.weaponOffset = ReadVector3(a.at("weaponOffset"), parameters.diveAttack.weaponOffset);
		}
	}
	if (j.contains("dangerAreaAttack")) {
		const json& a = j.at("dangerAreaAttack");
		ReadValue(a, "warningDuration", parameters.dangerAreaAttack.warningDuration);
		ReadValue(a, "radius", parameters.dangerAreaAttack.radius);
		ReadValue(a, "stageHalfExtent", parameters.dangerAreaAttack.stageHalfExtent);
	}
	if (j.contains("missileAttack")) {
		const json& a = j.at("missileAttack");
		ReadValue(a, "bulletCount", parameters.missileAttack.bulletCount);
		ReadValue(a, "flightDuration", parameters.missileAttack.flightDuration);
		ReadValue(a, "landingSpreadRadius", parameters.missileAttack.landingSpreadRadius);
		ReadValue(a, "impactRadius", parameters.missileAttack.impactRadius);
		ReadValue(a, "impactDuration", parameters.missileAttack.impactDuration);
	}

	/// ===遠距離攻撃=== ///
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
/// JSONへの書き込み
///-------------------------------------------///
bool BossComponent::SaveToJson(const std::string& filePath, const Parameters& parameters) {
	json j;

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

	j["attackCooldown"] = {
		{ "rotateAttack", parameters.attackCooldown.rotateAttack },
		{ "downwardSwingAttack", parameters.attackCooldown.downwardSwingAttack },
		{ "jumpSmashAttack", parameters.attackCooldown.jumpSmashAttack },
		{ "diveAttack", parameters.attackCooldown.diveAttack },
		{ "dangerAreaAttack", parameters.attackCooldown.dangerAreaAttack },
		{ "missileAttack", parameters.attackCooldown.missileAttack },
		{ "orbitingOrbs", parameters.attackCooldown.orbitingOrbs },
		{ "parabolicShot", parameters.attackCooldown.parabolicShot },
	};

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
		{ "weaponOffset", WriteVector3(parameters.diveAttack.weaponOffset) },
	};
	j["dangerAreaAttack"] = {
		{ "warningDuration", parameters.dangerAreaAttack.warningDuration },
		{ "radius", parameters.dangerAreaAttack.radius },
		{ "stageHalfExtent", parameters.dangerAreaAttack.stageHalfExtent },
	};
	j["missileAttack"] = {
		{ "bulletCount", parameters.missileAttack.bulletCount },
		{ "flightDuration", parameters.missileAttack.flightDuration },
		{ "landingSpreadRadius", parameters.missileAttack.landingSpreadRadius },
		{ "impactRadius", parameters.missileAttack.impactRadius },
		{ "impactDuration", parameters.missileAttack.impactDuration },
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

	std::ofstream ofs(filePath);
	if (!ofs.is_open()) {
		return false;
	}
	ofs << j.dump(4);
	return true;
}
