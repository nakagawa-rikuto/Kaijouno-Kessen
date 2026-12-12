#pragma once
///===Include===///
/// ===include=== ///
// ParticleGroup
#include "Engine/Graphics/Particle/ParticleGroup.h"
#include "Engine/Graphics/Particle/ParticleDefinition.h"
#include "Engine/Graphics/Particle/ParticleParameter.h"
// c++
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace MiiEngine {
	///=====================================================///
	/// ParticleManager
	///=====================================================///
	class ParticleManager {
	public:
		/// <summary>
		/// 定義と稼働中グループの一覧を空の状態で作る。
		/// </summary>
		ParticleManager() = default;

		/// <summary>
		/// 管理中のグループと定義を解放する。
		/// </summary>
		~ParticleManager();

		/// <summary>
		/// JSON から定義を読み込み、新規登録または現行形式の定義を更新する。
		/// </summary>
		/// <param name="jsonPath">JSONファイルのパス</param>
		/// <returns>読み込みに成功したかどうか</returns>
		void LoadParticleDefinition(const std::string& jsonPath);

		/// <summary>
		/// 指定名で単一エミッターの定義を登録する。
		/// </summary>
		/// <param name="name">パーティクルの名前</param>
		/// <param name="definition">パーティクル定義</param>
		void AddParticleDefinition(const std::string& name, const ParticleDefinition& definition);

		/// <summary>
		/// 指定名の定義からグループを生成し、管理中のグループを指すポインターを返す。
		/// </summary>
		/// <param name="name">発生させるパーティクルの名前</param>
		/// <param name="translate">発生させる場所</param>
		/// <returns>生成されたParticleGroupへのポインタ（nullptrの場合は失敗）</returns>
		ParticleGroup* Emit(const std::string& name, const Vector3& translate);

		/// <summary>
		/// 指定名の定義に初期スケール・回転を反映して生成し、弱参照を返す。
		/// </summary>
		std::weak_ptr<ParticleGroup> Emit(const std::string& name, const Vector3& translate, const Vector3& scale,
			const std::optional<Vector3>& initialRotation = std::nullopt);

		/// <summary>
		/// 終了したグループを取り除き、稼働中のグループを更新する。
		/// </summary>
		void Update();

		/// <summary>
		/// 稼働中のグループの描画を呼び出す。
		/// </summary>
		/// <param name="mode">ブレンドモード</param>
		void Draw(BlendMode mode = BlendMode::kBlendModeAdd);

		/// <summary>
		/// 指定名で発生したグループをすべて停止する。
		/// </summary>
		/// <param name="name">停止するパーティクルの名前</param>
		void StopParticle(const std::string& name);

		/// <summary>
		/// 指定名の定義と、同名で稼働中のグループを取り除く。
		/// </summary>
		/// <param name="name">削除するパーティクルの名前</param>
		void RemoveParticleDefinition(const std::string& name);

		/// <summary>
		/// 稼働中のグループをすべて解放する。
		/// </summary>
		void RemoveAllParticles();

	public: ///===Setter===///
		// 指定名の定義と稼働中のグループにテクスチャを設定する。
		void SetTexture(const std::string& name, const std::string& textureName);
		// 指定名の定義と稼働中のグループにパラメータを設定する。
		void SetParameter(const std::string& name, ParticleParameter param, float value);

	public: ///===Getter===///
		// 指定名のエフェクトの先頭エミッターの定義を取得する。
		const ParticleDefinition* GetDefinition(const std::string& name) const;
		// 指定名のエフェクトの定義が登録済みか確認する。
		bool HasDefinition(const std::string& name) const;
		// 指定名で稼働中のグループの生存粒子数を合計する。
		uint32_t GetActiveParticleCount(const std::string& name) const;
		// 登録済みエフェクトの名前を一覧で返す。
		std::vector<std::string> GetDefinitionNames() const;
		// 指定名で稼働中のグループ数を数える。
		size_t GetActiveGroupCount(const std::string& name) const;

	private: ///===メンバ変数===///
		// 定義ベース
		std::map<std::string, ParticleEffectDefinition> definitions_;

		// アクティブなパーティクル
		std::vector<std::shared_ptr<ParticleGroup>> activeParticles_;

	private: ///===メンバ関数===///
		/// <summary>
		/// 指定した定義と位置でグループを作り、管理一覧に追加する。
		/// </summary>
		std::shared_ptr<ParticleGroup> Emit(const ParticleEffectDefinition& effect, const Vector3& translate);
	};
}
