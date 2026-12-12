#pragma once
///===Include===///
// Engine
#include "Engine/DataInfo/CData.h"
#include "Engine/DataInfo/ParticleData.h"
#include "Engine/DataInfo/BlendModeData.h"
// 関連ヘッダー
#include "ParticleParameter.h"
// c++
#include <string>
#include <vector>
// JSON
#include <json.hpp>

namespace MiiEngine {
    ///=====================================================///
    /// パーティクル定義データ
    ///=====================================================///
    struct ParticleDefinition {
    public:
        /// ===基本設定=== ///
        std::string name = "NewParticle";
        std::string modelName = "plane";
        shapeType shape = shapeType::kNone;
        uint32_t maxInstance = 100;

        /// ===設定グループ=== ///
        ParticlePhysicsSettings physics;       // 物理設定
        ParticleAppearanceSettings appearance; // 見た目設定
        ParticleRotationSettings rotation;     // 回転設定
        ParticleEmissionSettings emission;     // 発生設定
        ParticleAdvancedSettings advanced;     // 高度設定

        /// ===JSON変換=== ///

    public:
        /// <summary>
        /// 単一エミッターの基本・物理・見た目・発生設定を JSON に変換する。
        /// </summary>
        /// <returns>変換されたJSONオブジェクト</returns>
        nlohmann::json ToJson() const;

        /// <summary>
        /// 単一エミッターの JSON を読み込み、記載がない項目には既定値を使う。
        /// </summary>
        /// <param name="json">読み込むJSONオブジェクト</param>
        /// <returns>生成されたParticleDefinition</returns>
        static ParticleDefinition FromJson(const nlohmann::json& json);

    public: ///===Setter===///
        // 指定したパラメータに有効な数値を反映する。
        void SetParameter(ParticleParameter param, float value);

    private: ///===メンバ関数===///
        /// ===JSONヘルパー関数=== ///

        /// <summary>
        /// 3 次元ベクトルの XYZ 成分を JSON 配列に変換する。
        /// </summary>
        static nlohmann::json Vector3ToJson(const Vector3& vec);

        /// <summary>
        /// JSON 配列から XYZ 成分を読み取り、配列の長さが不足する場合はゼロを返す。
        /// </summary>
        static Vector3 JsonToVector3(const nlohmann::json& json);

        /// <summary>
        /// 4 次元ベクトルの成分を JSON 配列に変換する。
        /// </summary>
        static nlohmann::json Vector4ToJson(const Vector4& vec);

        /// <summary>
        /// JSON 配列から 4 成分を読み取り、配列の長さが不足する場合は全成分 1 を返す。
        /// </summary>
        static Vector4 JsonToVector4(const nlohmann::json& json);

        /// <summary>
        /// 渦巻き・追従・回転・速度減衰などの動作設定を JSON に変換する。
        /// </summary>
        static nlohmann::json MotionSettingsToJson(const ParticleMotionSettings& motion);

        /// <summary>
        /// JSON の動作設定を読み込み、省略された値には既定値を使う。
        /// </summary>
        static ParticleMotionSettings JsonToMotionSettings(const nlohmann::json& json);

        /// <summary>
        /// 発生パターンの種類と大きさ、発生数を JSON に変換する。
        /// </summary>
        static nlohmann::json EmissionPatternToJson(const ParticleEmissionPattern& pattern);

        /// <summary>
        /// JSON から発生パターンを読み込み、省略された値には既定値を使う。
        /// </summary>
        static ParticleEmissionPattern JsonToEmissionPattern(const nlohmann::json& json);

        /// <summary>
        /// グラデーションの色・補間・振動の設定を JSON に変換する。
        /// </summary>
        static nlohmann::json ColorGradientToJson(const ParticleColorGradient& gradient);

        /// <summary>
        /// JSON から色のグラデーション設定を読み込む。
        /// </summary>
        static ParticleColorGradient JsonToColorGradient(const nlohmann::json& json);

        /// <summary>
        /// スケールアニメーションの種類と倍率を JSON に変換する。
        /// </summary>
        static nlohmann::json ScaleAnimationToJson(const ParticleScaleAnimation animation);

        /// <summary>
        /// JSON からスケールアニメーションの設定を読み込む。
        /// </summary>
        static ParticleScaleAnimation JsonToScaleAnimation(const nlohmann::json& json);
    };

    struct ParticleEmitterDefinition {
        std::string name = "Emitter";
        bool enabled = true;
        bool billboard = true;
        BlendMode blend = BlendMode::kBlendModeAdd;
        ParticleDefinition settings;
        std::vector<ParticleUpdateModule> modules{
            ParticleUpdateModule::Integrate, ParticleUpdateModule::ColorCurve
        };
        std::vector<ParticleCurveKey> colorKeys{
            { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f } }, { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f } }
        };
        std::vector<ParticleCurveKey> scaleKeys{
            { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f } }, { 1.0f, { 0.5f, 0.5f, 0.5f, 0.0f } }
        };

    public: ///===Setter===///
        // エミッター設定を変更し、色の端点を編集したときはカーブにも反映する。
        void SetParameter(ParticleParameter param, float value);
    };

    struct ParticleEffectDefinition {
        static constexpr int kVersion = 2;
        static constexpr size_t kMaxEmitters = 32;
        std::string name = "NewParticle";
        std::vector<ParticleEmitterDefinition> emitters{ ParticleEmitterDefinition{} };
        bool legacy = false;

        /// <summary>
        /// エフェクトのバージョン・名前・各エミッターの設定を JSON に変換する。
        /// </summary>
        nlohmann::json ToJson() const;

        /// <summary>
        /// バージョンに応じてエミッター定義を検証して読み込み、旧形式にも対応する。
        /// </summary>
        static ParticleEffectDefinition FromJson(const nlohmann::json& json);

        /// <summary>
        /// 旧形式の設定から、同じ効果を表すエミッターと更新モジュールを組み立てる。
        /// </summary>
        static ParticleEffectDefinition FromLegacy(const ParticleDefinition& settings);
    };
}

///=====================================================///
/// shapeTypeのJSON変換ヘルパー
///=====================================================///
namespace nlohmann {
    template <>
    struct adl_serializer<MiiEngine::shapeType> {
        /// <summary>
        /// 描画形状を JSON 用の文字列に変換する。
        /// </summary>
        static void to_json(json& j, const MiiEngine::shapeType& type) {
            switch (type) {
            case MiiEngine::shapeType::kCircle:   j = "Circle"; break;
            case MiiEngine::shapeType::kCylinder: j = "Cylinder"; break;
            case MiiEngine::shapeType::kNone:     j = "None"; break;
            default:                   j = "None"; break;
            }
        }

        /// <summary>
        /// JSON の文字列から描画形状を読み取る。
        /// </summary>
        static void from_json(const json& j, MiiEngine::shapeType& type) {
            std::string str = j.get<std::string>();
            if (str == "Circle") type = MiiEngine::shapeType::kCircle;
            else if (str == "Cylinder") type = MiiEngine::shapeType::kCylinder;
            else type = MiiEngine::shapeType::kNone;
        }
    };

    // EmissionPatternのJSON変換
    template <>
    struct adl_serializer<MiiEngine::ParticleEmissionPattern::Pattern> {
        /// <summary>
        /// 発生パターンを JSON 用の文字列に変換する。
        /// </summary>
        static void to_json(json& j, const MiiEngine::ParticleEmissionPattern::Pattern& pattern) {
            switch (pattern) {
            case MiiEngine::ParticleEmissionPattern::Pattern::Point:  j = "Point"; break;
            case MiiEngine::ParticleEmissionPattern::Pattern::Sphere: j = "Sphere"; break;
            case MiiEngine::ParticleEmissionPattern::Pattern::Cone:   j = "Cone"; break;
            case MiiEngine::ParticleEmissionPattern::Pattern::Trail:  j = "Trail"; break;
            case MiiEngine::ParticleEmissionPattern::Pattern::Ring:   j = "Ring"; break;
            case MiiEngine::ParticleEmissionPattern::Pattern::Burst:  j = "Burst"; break;
            default: j = "Point"; break;
            }
        }

        /// <summary>
        /// JSON の文字列から発生パターンを読み取る。
        /// </summary>
        static void from_json(const json& j, MiiEngine::ParticleEmissionPattern::Pattern& pattern) {
            std::string str = j.get<std::string>();
            if (str == "Point") pattern = MiiEngine::ParticleEmissionPattern::Pattern::Point;
            else if (str == "Sphere") pattern = MiiEngine::ParticleEmissionPattern::Pattern::Sphere;
            else if (str == "Cone") pattern = MiiEngine::ParticleEmissionPattern::Pattern::Cone;
            else if (str == "Trail") pattern = MiiEngine::ParticleEmissionPattern::Pattern::Trail;
            else if (str == "Ring") pattern = MiiEngine::ParticleEmissionPattern::Pattern::Ring;
            else if (str == "Burst") pattern = MiiEngine::ParticleEmissionPattern::Pattern::Burst;
            else pattern = MiiEngine::ParticleEmissionPattern::Pattern::Point;
        }
    };

    // ScaleAnimationTypeのJSON変換
    template <>
    struct adl_serializer<MiiEngine::ParticleScaleAnimation::AnimationType> {
        /// <summary>
        /// スケールアニメーションの種類を JSON 用の文字列に変換する。
        /// </summary>
        static void to_json(json& j, const MiiEngine::ParticleScaleAnimation::AnimationType& type) {
            switch (type) {
            case MiiEngine::ParticleScaleAnimation::AnimationType::None:   j = "None"; break;
            case MiiEngine::ParticleScaleAnimation::AnimationType::Linear: j = "Linear"; break;
            case MiiEngine::ParticleScaleAnimation::AnimationType::EaseIn: j = "EaseIn"; break;
            case MiiEngine::ParticleScaleAnimation::AnimationType::EaseOut: j = "EaseOut"; break;
            case MiiEngine::ParticleScaleAnimation::AnimationType::Bounce: j = "Bounce"; break;
            case MiiEngine::ParticleScaleAnimation::AnimationType::Pulse:  j = "Pulse"; break;
            default: j = "None"; break;
            }
        }

        /// <summary>
        /// JSON の文字列からスケールアニメーションの種類を読み取る。
        /// </summary>
        static void from_json(const json& j, MiiEngine::ParticleScaleAnimation::AnimationType& type) {
            std::string str = j.get<std::string>();
            if (str == "None") type = MiiEngine::ParticleScaleAnimation::AnimationType::None;
            else if (str == "Linear") type = MiiEngine::ParticleScaleAnimation::AnimationType::Linear;
            else if (str == "EaseIn") type = MiiEngine::ParticleScaleAnimation::AnimationType::EaseIn;
            else if (str == "EaseOut") type = MiiEngine::ParticleScaleAnimation::AnimationType::EaseOut;
            else if (str == "Bounce") type = MiiEngine::ParticleScaleAnimation::AnimationType::Bounce;
            else if (str == "Pulse") type = MiiEngine::ParticleScaleAnimation::AnimationType::Pulse;
            else type = MiiEngine::ParticleScaleAnimation::AnimationType::None;
        }
    };
}
