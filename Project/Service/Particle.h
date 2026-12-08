#pragma once
/// ===include=== ///
// ParticleGroup
#include "Engine/Graphics/Particle/ParticleGroup.h"
// c++
#include <memory>
#include <optional>
#include <string>
#include <vector>
// Math
#include "Math/Vector3.h"

/// ===前方宣言=== ///
namespace MiiEngine {
	struct ParticleDefinition;
	enum class ParticleParameter;
}

namespace Service {
	///=====================================================///
	/// Particle
	///=====================================================///
	class Particle {
	public:
		/// ===定義の管理=== ///

		/// <summary>
		/// JSON からエフェクト定義を読み込み、同名の定義を登録または更新する。
		/// </summary>
		/// <param name="jsonPath">JSONファイルのパス</param>
		/// <returns>読み込みに成功したかどうか</returns>
		static void LoadParticleDefinition(const std::string& jsonPath);

		/// <summary>
		/// 指定名で単一エミッターの定義を登録する。
		/// </summary>
		/// <param name="name">パーティクルの名前</param>
		/// <param name="definition">パーティクル定義</param>
		static void AddParticleDefinition(const std::string& name, const MiiEngine::ParticleDefinition& definition);

		/// <summary>
		/// 指定名の定義からグループを生成し、管理中のグループを指すポインターを返す。
		/// </summary>
		/// <param name="name">発生させるパーティクルの名前</param>
		/// <param name="translate">発生させる場所</param>
		/// <returns>生成されたParticleGroupへのポインタ（nullptrの場合は失敗）</returns>
		static MiiEngine::ParticleGroup* Emit(const std::string& name, const Vector3& translate);

		/// <summary>
		/// 指定名の定義に初期スケール・回転を反映して生成し、弱参照を返す。
		/// </summary>
		static std::weak_ptr<MiiEngine::ParticleGroup> Emit(const std::string& name, const Vector3& translate,
			const Vector3& scale, const std::optional<Vector3>& initialRotation = std::nullopt);

		/// <summary>
		/// 指定名で発生したグループをすべて停止する。
		/// </summary>
		/// <param name="name">停止するパーティクルの名前</param>
		static void StopParticle(const std::string& name);

		/// <summary>
		/// 指定名の定義と、同名で稼働中のグループを取り除く。
		/// </summary>
		/// <param name="name">削除するパーティクルの名前</param>
		static void RemoveParticleDefinition(const std::string& name);

		/// <summary>
		/// 稼働中のグループをすべて解放する。
		/// </summary>
		static void RemoveAllParticles();

	public: /// ===設定=== ///
		/// <summary>
		/// 指定名の定義と稼働中のグループにテクスチャを設定する。
		/// </summary>
		/// <param name="name">テクスチャを設定するパーティクルの名前</param>
		/// <param name="textureName">設定するテクスチャの名前</param>
		static void SetTexture(const std::string& name, const std::string& textureName);

		/// <summary>
		/// 指定名の定義と稼働中のグループにパラメータを設定する。
		/// </summary>
		/// <param name="name">対象パーティクルの名前</param>
		/// <param name="param">変更するパラメータ</param>
		/// <param name="value">設定する値</param>
		static void SetParameter(const std::string& name, MiiEngine::ParticleParameter param, float value);

	public: /// ===取得=== ///
		/// <summary>
		/// 指定名のエフェクトの先頭エミッターの定義を取得する。
		/// </summary>
		/// <param name="name">取得するパーティクルの名前</param>
		/// <returns>パーティクル定義へのポインタ（存在しない場合はnullptr）</returns>
		static const MiiEngine::ParticleDefinition* GetDefinition(const std::string& name);

		/// <summary>
		/// 指定名のエフェクトの定義が登録済みか確認する。
		/// </summary>
		/// <param name="name">確認するパーティクルの名前</param>
		/// <returns>登録されている場合はtrue</returns>
		static bool HasDefinition(const std::string& name);

		/// <summary>
		/// 指定名で稼働中のグループの生存粒子数を合計する。
		/// </summary>
		/// <param name="name">対象パーティクルの名前</param>
		/// <returns>アクティブなパーティクルの総数</returns>
		static uint32_t GetActiveParticleCount(const std::string& name);

		/// <summary>
		/// 登録済みエフェクトの名前を一覧で返す。
		/// </summary>
		/// <returns>定義名のリスト</returns>
		static std::vector<std::string> GetDefinitionNames();

		/// <summary>
		/// 指定名で稼働中のグループ数を数える。
		/// </summary>
		/// <param name="name">対象パーティクルの名前</param>
		/// <returns>アクティブなグループ数</returns>
		static size_t GetActiveGroupCount(const std::string& name);
	};
}
