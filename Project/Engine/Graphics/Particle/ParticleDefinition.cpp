///===Include===///
// 対応するヘッダー
#include "ParticleDefinition.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace MiiEngine {
    ///-------------------------------------------///
    /// 指定したパラメータに有効な数値を反映する
    ///-------------------------------------------///
    void ParticleDefinition::SetParameter(ParticleParameter param, float value) {
        if (!std::isfinite(value)) return;
        switch (param) {
            // 物理パラメータ
        case ParticleParameter::Gravity:
            physics.gravity = value;
            break;
        case ParticleParameter::ExplosionRadiusX:
            physics.explosionRange.x = value;
            break;
        case ParticleParameter::ExplosionRadiusY:
            physics.explosionRange.y = value;
            break;
        case ParticleParameter::ExplosionRadiusZ:
            physics.explosionRange.z = value;
            break;
        case ParticleParameter::UpwardForce:
            physics.upwardForce = value;
            break;
        case ParticleParameter::AccelerationX:
            physics.acceleration.x = value;
            break;
        case ParticleParameter::AccelerationY:
            physics.acceleration.y = value;
            break;
        case ParticleParameter::AccelerationZ:
            physics.acceleration.z = value;
            break;

            // 発生パラメータ
        case ParticleParameter::EmissionRate:
            emission.emissionRate = value;
            break;
        case ParticleParameter::Frequency:
            emission.frequency = value;
            break;
        case ParticleParameter::LifetimeMin:
            emission.lifetimeMin = value;
            break;
        case ParticleParameter::LifetimeMax:
            emission.lifetimeMax = value;
            break;
        case ParticleParameter::BurstCount:
            emission.burstCount = static_cast<uint32_t>(std::clamp(static_cast<double>(value), 0.0, static_cast<double>(UINT32_MAX)));
            break;

            // 見た目パラメータ
        case ParticleParameter::StartColorR:
            appearance.startColor.x = value;
            break;
        case ParticleParameter::StartColorG:
            appearance.startColor.y = value;
            break;
        case ParticleParameter::StartColorB:
            appearance.startColor.z = value;
            break;
        case ParticleParameter::StartColorA:
            appearance.startColor.w = value;
            break;
        case ParticleParameter::EndColorR:
            appearance.endColor.x = value;
            break;
        case ParticleParameter::EndColorG:
            appearance.endColor.y = value;
            break;
        case ParticleParameter::EndColorB:
            appearance.endColor.z = value;
            break;
        case ParticleParameter::EndColorA:
            appearance.endColor.w = value;
            break;

            // 回転パラメータ
        case ParticleParameter::RotationSpeedX:
            rotation.rotationSpeedMin.x = value;
            break;
        case ParticleParameter::RotationSpeedY:
            rotation.rotationSpeedMin.y = value;
            break;
        case ParticleParameter::RotationSpeedZ:
            rotation.rotationSpeedMin.z = value;
            break;

            // 速度パラメータ
        case ParticleParameter::VelocityMinX:
            physics.velocityMin.x = value;
            break;
        case ParticleParameter::VelocityMinY:
            physics.velocityMin.y = value;
            break;
        case ParticleParameter::VelocityMinZ:
            physics.velocityMin.z = value;
            break;
        case ParticleParameter::VelocityMaxX:
            physics.velocityMax.x = value;
            break;
        case ParticleParameter::VelocityMaxY:
            physics.velocityMax.y = value;
            break;
        case ParticleParameter::VelocityMaxZ:
            physics.velocityMax.z = value;
            break;
        }
    }

    ///-------------------------------------------///
    /// エミッター設定を変更し、色の端点を編集したときはカーブにも反映する
    ///-------------------------------------------///
    void ParticleEmitterDefinition::SetParameter(ParticleParameter param, float value) {
        if (!std::isfinite(value)) return;
        settings.SetParameter(param, value);

        // 既存の色パラメータ操作をカーブの始点・終点にも反映する。
        if (!colorKeys.empty()) {
            auto& start = colorKeys.front().value;
            auto& end = colorKeys.back().value;
            switch (param) {
            case ParticleParameter::StartColorR: start.x = value; break;
            case ParticleParameter::StartColorG: start.y = value; break;
            case ParticleParameter::StartColorB: start.z = value; break;
            case ParticleParameter::StartColorA: start.w = value; break;
            case ParticleParameter::EndColorR: end.x = value; break;
            case ParticleParameter::EndColorG: end.y = value; break;
            case ParticleParameter::EndColorB: end.z = value; break;
            case ParticleParameter::EndColorA: end.w = value; break;
            default: break;
            }
        }
    }

	///-------------------------------------------///
	/// 単一エミッターの基本・物理・見た目・発生設定を JSON に変換する
	///-------------------------------------------///
	nlohmann::json ParticleDefinition::ToJson() const {
		nlohmann::json j;

		// 基本設定
		j["name"] = name;
		j["modelName"] = modelName;
		j["shape"] = shape;
		j["maxInstance"] = maxInstance;

		// 物理設定
		j["physics"] = {
			{"velocityMin", Vector3ToJson(physics.velocityMin)},
			{"velocityMax", Vector3ToJson(physics.velocityMax)},
			{"acceleration", Vector3ToJson(physics.acceleration)},
			{"gravity", physics.gravity},
			{"explosionRange", Vector3ToJson(physics.explosionRange)},
			{"upwardForce", physics.upwardForce},
			{"useRandomVelocity", physics.useRandomVelocity}
		};

		// 見た目設定
		j["appearance"] = {
			{"startColor", Vector4ToJson(appearance.startColor)},
			{"endColor", Vector4ToJson(appearance.endColor)},
			{"startScaleMin", Vector3ToJson(appearance.startScaleMin)},
			{"startScaleMax", Vector3ToJson(appearance.startScaleMax)},
			{"endScale", Vector3ToJson(appearance.endScale)},
			{"texturePath", appearance.texturePath},
			{"useColorGradient", appearance.useColorGradient},
			{"useScaleAnimation", appearance.useScaleAnimation}
		};

		// 回転設定
		j["rotation"] = {
			{"initialRotationMin", Vector3ToJson(rotation.initialRotationMin)},
			{"initialRotationMax", Vector3ToJson(rotation.initialRotationMax)},
			{"rotationSpeedMin", Vector3ToJson(rotation.rotationSpeedMin)},
			{"rotationSpeedMax", Vector3ToJson(rotation.rotationSpeedMax)},
			{"randomRotation", rotation.randomRotation},
			{"enableRotation", rotation.enableRotation},
			{"randomInitialRotation", rotation.randomInitialRotation}
		};

		// 発生設定
		j["emission"] = {
			{"lifetimeMin", emission.lifetimeMin},
			{"lifetimeMax", emission.lifetimeMax},
			{"emissionRate", emission.emissionRate},
			{"burstCount", emission.burstCount},
			{"frequency", emission.frequency},
			{"isBurst", emission.isBurst}
		};

		// 高度設定
		j["advanced"] = {
			{"motion", MotionSettingsToJson(advanced.motion)},
			{"emissionPattern", EmissionPatternToJson(advanced.emissionPattern)},
			{"colorGradient", ColorGradientToJson(advanced.colorGradient)},
			{"scaleAnimation", ScaleAnimationToJson(advanced.scaleAnimation)},
			{"isTrajectoryParticle", advanced.isTrajectoryParticle},
			{"trailSpacing", advanced.trailSpacing},
			{"clearOnStop", advanced.clearOnStop}
		};

		return j;
	}

	///-------------------------------------------///
	/// 単一エミッターの JSON を読み込み、記載がない項目には既定値を使う
	///-------------------------------------------///
	ParticleDefinition ParticleDefinition::FromJson(const nlohmann::json& json) {
		ParticleDefinition def;

		// 基本設定
		if (json.contains("name")) def.name = json["name"];
		if (json.contains("modelName")) def.modelName = json["modelName"];
		if (json.contains("shape")) def.shape = json["shape"];
		if (json.contains("maxInstance")) def.maxInstance = json["maxInstance"];

		// 物理設定
		if (json.contains("physics")) {
			const auto& p = json["physics"];
			if (p.contains("velocityMin")) def.physics.velocityMin = JsonToVector3(p["velocityMin"]);
			if (p.contains("velocityMax")) def.physics.velocityMax = JsonToVector3(p["velocityMax"]);
			if (p.contains("acceleration")) def.physics.acceleration = JsonToVector3(p["acceleration"]);
			if (p.contains("gravity")) def.physics.gravity = p["gravity"];
			if (p.contains("explosionRange")) {
				def.physics.explosionRange = JsonToVector3(p["explosionRange"]);
			} else if (p.contains("explosionRadius")) {
				// 古い形式（float）の場合は全軸に同じ値を設定
				float radius = p["explosionRadius"];
				def.physics.explosionRange = { radius, radius, radius };
			}
			if (p.contains("upwardForce")) def.physics.upwardForce = p["upwardForce"];
			if (p.contains("useRandomVelocity")) def.physics.useRandomVelocity = p["useRandomVelocity"];
		}

		// 見た目設定
		if (json.contains("appearance")) {
			const auto& a = json["appearance"];
			if (a.contains("startColor")) def.appearance.startColor = JsonToVector4(a["startColor"]);
			if (a.contains("endColor")) def.appearance.endColor = JsonToVector4(a["endColor"]);
			if (a.contains("startScaleMin")) def.appearance.startScaleMin = JsonToVector3(a["startScaleMin"]);
			if (a.contains("startScaleMax")) def.appearance.startScaleMax = JsonToVector3(a["startScaleMax"]);
			if (a.contains("endScale")) def.appearance.endScale = JsonToVector3(a["endScale"]);
			if (a.contains("texturePath")) def.appearance.texturePath = a["texturePath"];
			if (a.contains("useColorGradient")) def.appearance.useColorGradient = a["useColorGradient"];
			if (a.contains("useScaleAnimation")) def.appearance.useScaleAnimation = a["useScaleAnimation"];
		}

		// 回転設定
		if (json.contains("rotation")) {
			const auto& r = json["rotation"];
			if (r.contains("initialRotationMin")) def.rotation.initialRotationMin = JsonToVector3(r["initialRotationMin"]);
			if (r.contains("initialRotationMax")) def.rotation.initialRotationMax = JsonToVector3(r["initialRotationMax"]);
			if (r.contains("rotationSpeedMin")) def.rotation.rotationSpeedMin = JsonToVector3(r["rotationSpeedMin"]);
			if (r.contains("rotationSpeedMax")) def.rotation.rotationSpeedMax = JsonToVector3(r["rotationSpeedMax"]);
			if (r.contains("randomRotation")) def.rotation.randomRotation = r["randomRotation"];
			if (r.contains("enableRotation")) def.rotation.enableRotation = r["enableRotation"];
			if (r.contains("randomInitialRotation")) def.rotation.randomInitialRotation = r["randomInitialRotation"];
		}

		// 発生設定
		if (json.contains("emission")) {
			const auto& e = json["emission"];
			if (e.contains("lifetimeMin")) def.emission.lifetimeMin = e["lifetimeMin"];
			if (e.contains("lifetimeMax")) def.emission.lifetimeMax = e["lifetimeMax"];
			if (e.contains("emissionRate")) def.emission.emissionRate = e["emissionRate"];
			if (e.contains("burstCount")) def.emission.burstCount = e["burstCount"];
			if (e.contains("frequency")) def.emission.frequency = e["frequency"];
			if (e.contains("isBurst")) def.emission.isBurst = e["isBurst"];
		}

		// 高度設定
		if (json.contains("advanced")) {
			const auto& adv = json["advanced"];
			if (adv.contains("motion")) def.advanced.motion = JsonToMotionSettings(adv["motion"]);
			if (adv.contains("emissionPattern")) def.advanced.emissionPattern = JsonToEmissionPattern(adv["emissionPattern"]);
			if (adv.contains("colorGradient")) def.advanced.colorGradient = JsonToColorGradient(adv["colorGradient"]);
			if (adv.contains("scaleAnimation")) def.advanced.scaleAnimation = JsonToScaleAnimation(adv["scaleAnimation"]);
			if (adv.contains("isTrajectoryParticle")) def.advanced.isTrajectoryParticle = adv["isTrajectoryParticle"];
			if (adv.contains("trailSpacing")) def.advanced.trailSpacing = adv["trailSpacing"];
			if (adv.contains("clearOnStop")) def.advanced.clearOnStop = adv["clearOnStop"];
		}

		return def;
	}

	///-------------------------------------------///
	/// 3 次元ベクトルの XYZ 成分を JSON 配列に変換する
	///-------------------------------------------///
	nlohmann::json ParticleDefinition::Vector3ToJson(const Vector3& vec) {
		return nlohmann::json::array({ vec.x, vec.y, vec.z });
	}

	///-------------------------------------------///
	/// JSON 配列から XYZ 成分を読み取り、配列の長さが不足する場合はゼロを返す
	///-------------------------------------------///
	Vector3 ParticleDefinition::JsonToVector3(const nlohmann::json& json) {
		if (json.is_array() && json.size() >= 3) {
			return Vector3{ json[0], json[1], json[2] };
		}
		return Vector3{ 0.0f, 0.0f, 0.0f };
	}

	///-------------------------------------------///
	/// 4 次元ベクトルの成分を JSON 配列に変換する
	///-------------------------------------------///
	nlohmann::json ParticleDefinition::Vector4ToJson(const Vector4& vec) {
		return nlohmann::json::array({ vec.x, vec.y, vec.z, vec.w });
	}

	///-------------------------------------------///
	/// JSON 配列から 4 成分を読み取り、配列の長さが不足する場合は全成分 1 を返す
	///-------------------------------------------///
	Vector4 ParticleDefinition::JsonToVector4(const nlohmann::json& json) {
		if (json.is_array() && json.size() >= 4) {
			return Vector4{ json[0], json[1], json[2], json[3] };
		}
		return Vector4{ 1.0f, 1.0f, 1.0f, 1.0f };
	}

	///-------------------------------------------///
	/// 渦巻き・追従・回転・速度減衰などの動作設定を JSON に変換する
	///-------------------------------------------///
	nlohmann::json ParticleDefinition::MotionSettingsToJson(const ParticleMotionSettings& motion) {
		// 速度や回転などの運動設定を JSON に書き出す。
		return {
			{"enableSwirling", motion.enableSwirling},
			{"swirlingSpeed", motion.swirlingSpeed},
			{"expansionRate", motion.expansionRate},
			{"followEmitter", motion.followEmitter},
			{"followStrength", motion.followStrength},
			{"useRotationInfluence", motion.useRotationInfluence},
			{"rotationInfluence", motion.rotationInfluence},
			{"velocityDamping", motion.velocityDamping},
			{"enableBillboardRotation", motion.enableBillboardRotation},
			{"billboardRotationSpeed", motion.billboardRotationSpeed}
		};
	}

	///-------------------------------------------///
	/// JSON の動作設定を読み込み、省略された値には既定値を使う
	///-------------------------------------------///
	ParticleMotionSettings ParticleDefinition::JsonToMotionSettings(const nlohmann::json& json) {
		// JSON から運動設定を読み込み、未指定の項目には既定値を使う。
		ParticleMotionSettings motion;
		if (json.contains("enableSwirling")) motion.enableSwirling = json["enableSwirling"];
		if (json.contains("swirlingSpeed")) motion.swirlingSpeed = json["swirlingSpeed"];
		if (json.contains("expansionRate")) motion.expansionRate = json["expansionRate"];
		if (json.contains("followEmitter")) motion.followEmitter = json["followEmitter"];
		if (json.contains("followStrength")) motion.followStrength = json["followStrength"];
		if (json.contains("useRotationInfluence")) motion.useRotationInfluence = json["useRotationInfluence"];
		if (json.contains("rotationInfluence")) motion.rotationInfluence = json["rotationInfluence"];
		if (json.contains("velocityDamping")) motion.velocityDamping = json["velocityDamping"];
		if (json.contains("enableBillboardRotation")) motion.enableBillboardRotation = json["enableBillboardRotation"];
		if (json.contains("billboardRotationSpeed")) motion.billboardRotationSpeed = json["billboardRotationSpeed"];
		return motion;
	}

	///-------------------------------------------///
	/// 発生パターンの種類と大きさ、発生数を JSON に変換する
	///-------------------------------------------///
	nlohmann::json ParticleDefinition::EmissionPatternToJson(const ParticleEmissionPattern& pattern) {
		return {
		   {"pattern", pattern.pattern},
		   {"patternRadius", pattern.patternRadius},
		   {"patternAngle", pattern.patternAngle},
		   {"particlesPerEmit", pattern.particlesPerEmit}
		};
	}

	///-------------------------------------------///
	/// JSON から発生パターンを読み込み、省略された値には既定値を使う
	///-------------------------------------------///
	ParticleEmissionPattern ParticleDefinition::JsonToEmissionPattern(const nlohmann::json& json) {
		ParticleEmissionPattern pattern;
		if (json.contains("pattern")) pattern.pattern = json["pattern"];
		if (json.contains("patternRadius")) pattern.patternRadius = json["patternRadius"];
		if (json.contains("patternAngle")) pattern.patternAngle = json["patternAngle"];
		if (json.contains("particlesPerEmit")) pattern.particlesPerEmit = json["particlesPerEmit"];
		return pattern;
	}

	///-------------------------------------------///
	/// グラデーションの色・補間・振動の設定を JSON に変換する
	///-------------------------------------------///
	nlohmann::json ParticleDefinition::ColorGradientToJson(const ParticleColorGradient& gradient) {
		return {
			{"useGradient", gradient.useGradient},
			{"primaryColor", Vector4ToJson(gradient.primaryColor)},
			{"secondaryColor", Vector4ToJson(gradient.secondaryColor)},
			{"colorBlendCurve", gradient.colorBlendCurve},
			{"oscillateColor", gradient.oscillateColor}
		};
	}

	///-------------------------------------------///
	/// JSON から色のグラデーション設定を読み込む
	///-------------------------------------------///
	ParticleColorGradient ParticleDefinition::JsonToColorGradient(const nlohmann::json& json) {
		ParticleColorGradient gradient;
		if (json.contains("useGradient")) gradient.useGradient = json["useGradient"];
		if (json.contains("primaryColor")) gradient.primaryColor = JsonToVector4(json["primaryColor"]);
		if (json.contains("secondaryColor")) gradient.secondaryColor = JsonToVector4(json["secondaryColor"]);
		if (json.contains("colorBlendCurve")) gradient.colorBlendCurve = json["colorBlendCurve"];
		if (json.contains("oscillateColor")) gradient.oscillateColor = json["oscillateColor"];
		return gradient;
	}

	///-------------------------------------------///
	/// スケールアニメーションの種類と倍率を JSON に変換する
	///-------------------------------------------///
	nlohmann::json ParticleDefinition::ScaleAnimationToJson(const ParticleScaleAnimation animation) {
		return {
			{"type", animation.type},
			{"startScale", animation.startScale},
			{"maxScale", animation.maxScale},
			{"endScale", animation.endScale}
		};
	}

	///-------------------------------------------///
	/// JSON からスケールアニメーションの設定を読み込む
	///-------------------------------------------///
	ParticleScaleAnimation ParticleDefinition::JsonToScaleAnimation(const nlohmann::json& json) {
		ParticleScaleAnimation animation;
		if (json.contains("type")) animation.type = json["type"];
		if (json.contains("startScale")) animation.startScale = json["startScale"];
		if (json.contains("maxScale")) animation.maxScale = json["maxScale"];
		if (json.contains("endScale")) animation.endScale = json["endScale"];
		return animation;
	}

    namespace {
        using Json = nlohmann::json;

        ///-------------------------------------------///
        /// キーフレームの時刻と値を JSON の配列に変換する
        ///-------------------------------------------///
        Json SaveKeys(const std::vector<ParticleCurveKey>& keys) {
            Json result = Json::array();
            for (const auto& key : keys) {
                result.push_back({ {"time", key.time}, {"value", { key.value.x, key.value.y, key.value.z, key.value.w }} });
            }
            return result;
        }

        ///-------------------------------------------///
        /// JSON のキー数・時刻の範囲と順序・値を検証してカーブを読み込む
        ///-------------------------------------------///
        std::vector<ParticleCurveKey> ReadKeys(const Json& json) {
            // カーブのキー数を検証してから各キーを読み込む。
            if (!json.is_array() || json.empty() || json.size() > ParticleUpdateProgram::kMaxKeys) {
                throw std::invalid_argument("A particle curve requires 1 to 8 keys");
            }
            std::vector<ParticleCurveKey> keys;
            float previousTime = -1.0f;
            for (const auto& key : json) {
                const float time = key.at("time").get<float>();
                const auto value = key.at("value").get<std::array<float, 4>>();
                if (!std::isfinite(time) || time < 0.0f || time > 1.0f || time <= previousTime ||
                    !std::ranges::all_of(value, [](float component) { return std::isfinite(component); })) {
                    throw std::invalid_argument("Invalid particle curve key");
                }
                keys.push_back({ time, { value[0], value[1], value[2], value[3] } });
                previousTime = time;
            }
            return keys;
        }
    }

    ///-------------------------------------------///
    /// エフェクトのバージョン・名前・各エミッターの設定を JSON に変換する
    ///-------------------------------------------///
    nlohmann::json ParticleEffectDefinition::ToJson() const {
        // パーティクル定義の保存項目を JSON に書き出す。
        Json list = Json::array();
        for (const auto& emitter : emitters) {
            list.push_back({
                {"name", emitter.name}, {"enabled", emitter.enabled}, {"billboard", emitter.billboard},
                {"blend", emitter.blend}, {"settings", emitter.settings.ToJson()},
                {"modules", emitter.modules}, {"colorKeys", SaveKeys(emitter.colorKeys)},
                {"scaleKeys", SaveKeys(emitter.scaleKeys)}
            });
        }
        return { {"version", kVersion}, {"name", name}, {"emitters", std::move(list)} };
    }

    ///-------------------------------------------///
    /// バージョンに応じてエミッター定義を検証して読み込み、旧形式にも対応する
    ///-------------------------------------------///
    ParticleEffectDefinition ParticleEffectDefinition::FromJson(const nlohmann::json& json) {
        // オブジェクトの形式を確認し、旧形式なら互換用の変換を行う。
        if (!json.is_object()) throw std::invalid_argument("Expected a particle JSON object");
        if (!json.contains("version") && !json.contains("emitters")) {
            return FromLegacy(ParticleDefinition::FromJson(json));
        }

        // バージョンとエミッター数が読み込める範囲にあるか確認する。
        if (json.at("version").get<int>() != kVersion) {
            throw std::invalid_argument("Unsupported particle effect version");
        }
        const auto& list = json.at("emitters");
        if (!list.is_array() || list.empty() || list.size() > kMaxEmitters) {
            throw std::invalid_argument("A particle effect requires 1 to 32 emitters");
        }

        ParticleEffectDefinition effect;
        effect.name = json.at("name").get<std::string>();
        if (effect.name.empty()) throw std::invalid_argument("Particle effect name is empty");
        effect.emitters.clear();

        // エミッターごとの描画設定、容量、寿命と発生方法を読み込んで検証する。
        for (const auto& entry : list) {
            ParticleEmitterDefinition emitter;
            emitter.name = entry.at("name").get<std::string>();
            emitter.enabled = entry.at("enabled").get<bool>();
            emitter.billboard = entry.at("billboard").get<bool>();
            const int blend = entry.at("blend").get<int>();
            if (blend < 0 || blend >= kCountOfBlendMode) throw std::invalid_argument("Invalid particle blend mode");
            emitter.blend = static_cast<BlendMode>(blend);
            const auto& settings = entry.at("settings");
            if (!settings.is_object()) throw std::invalid_argument("Expected particle emitter settings");
            emitter.settings = ParticleDefinition::FromJson(settings);
            if (emitter.settings.maxInstance == 0 || emitter.settings.maxInstance > 10000 ||
                emitter.settings.shape < shapeType::kCircle || emitter.settings.shape > shapeType::kNone) {
                throw std::invalid_argument("Invalid particle capacity or renderer shape");
            }
            const auto& emission = emitter.settings.emission;
            if (emission.lifetimeMin <= 0.0f || emission.lifetimeMax <= 0.0f ||
                !std::isfinite(emission.frequency) || !std::isfinite(emission.emissionRate) ||
                emission.frequency < 0.0f || emission.emissionRate < 0.0f ||
                emission.emissionRate > 10000.0f) {
                throw std::invalid_argument("Invalid particle emission or lifetime");
            }

            // 更新順を保持しながら、モジュールの上限・番号・重複を検証する。
            const auto& modules = entry.at("modules");
            if (!modules.is_array() || modules.size() > ParticleUpdateProgram::kMaxModules) {
                throw std::invalid_argument("Invalid particle module count");
            }
            emitter.modules.clear();
            for (const auto& item : modules) {
                const int value = item.get<int>();
                if (value < 0 || value >= static_cast<int>(ParticleUpdateModule::Count)) {
                    throw std::invalid_argument("Unknown particle update module");
                }
                const auto module = static_cast<ParticleUpdateModule>(value);
                if (std::ranges::find(emitter.modules, module) != emitter.modules.end()) {
                    throw std::invalid_argument("Duplicate particle update module");
                }
                emitter.modules.push_back(module);
            }

            // 色とスケールのカーブを読み込み、定義済みエミッターに追加する。
            emitter.colorKeys = ReadKeys(entry.at("colorKeys"));
            emitter.scaleKeys = ReadKeys(entry.at("scaleKeys"));
            effect.emitters.push_back(std::move(emitter));
        }
        return effect;
    }

    ///-------------------------------------------///
    /// 旧形式の設定から、同じ効果を表すエミッターと更新モジュールを組み立てる
    ///-------------------------------------------///
    ParticleEffectDefinition ParticleEffectDefinition::FromLegacy(const ParticleDefinition& settings) {
        using Module = ParticleUpdateModule;
        ParticleEffectDefinition effect;
        effect.name = settings.name;
        effect.legacy = true;
        auto& emitter = effect.emitters.front();
        emitter.name = settings.name;
        emitter.settings = settings;
        emitter.billboard = settings.shape == shapeType::kNone;

        // 旧形式で有効な動作を、対応する更新モジュールに変換する。
        emitter.modules = { Module::Gravity, Module::Acceleration, Module::Integrate };
        const auto& appearance = settings.appearance;
        const auto& motion = settings.advanced.motion;
        if (settings.rotation.enableRotation) emitter.modules.push_back(Module::Rotation);
        if (appearance.useColorGradient) emitter.modules.push_back(Module::ColorCurve);
        if (appearance.useScaleAnimation) emitter.modules.push_back(Module::ScaleCurve);
        if (motion.followEmitter) emitter.modules.push_back(Module::Follow);
        if (motion.enableVelocityDamping) emitter.modules.push_back(Module::Damping);
        if (motion.enableSwirling) emitter.modules.push_back(Module::Swirl);
        if (motion.useRotationInfluence) emitter.modules.push_back(Module::RotationInfluence);
        if (motion.enableBillboardRotation) emitter.modules.push_back(Module::BillboardSpin);

        // 色とスケールの開始値・終了値から、2 点のカーブを組み立てる。
        const auto startScale = (appearance.startScaleMin + appearance.startScaleMax) * 0.5f;
        const auto& endScale = appearance.endScale;
        emitter.colorKeys = { { 0.0f, appearance.startColor }, { 1.0f, appearance.endColor } };
        emitter.scaleKeys = {
            { 0.0f, { startScale.x, startScale.y, startScale.z, 0.0f } },
            { 1.0f, { endScale.x, endScale.y, endScale.z, 0.0f } }
        };
        return effect;
    }
}
