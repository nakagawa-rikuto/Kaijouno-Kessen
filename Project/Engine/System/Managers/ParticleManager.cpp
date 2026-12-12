///===Include===///
// 対応するヘッダー
#include "ParticleManager.h"
// c++
#include <fstream>
#include <filesystem>
#include <cassert>

namespace MiiEngine {
	///-------------------------------------------///
	/// 指定名の定義と稼働中のグループにテクスチャを設定する
	///-------------------------------------------///
	void ParticleManager::SetTexture(const std::string& name, const std::string& textureName) {
		// 定義を更新
		auto defIt = definitions_.find(name);
		if (defIt != definitions_.end()) {
			for (auto& emitter : defIt->second.emitters) emitter.settings.appearance.texturePath = textureName;
		}

		// アクティブなパーティクルにも適用
		for (auto& particle : activeParticles_) {
			if (particle->GetDefinition().name == name) {
				particle->SetTexture(textureName);
			}
		}
	}

	///-------------------------------------------///
	/// 指定名の定義と稼働中のグループにパラメータを設定する
	///-------------------------------------------///
	void ParticleManager::SetParameter(const std::string& name, ParticleParameter param, float value) {
		// 定義を更新
		auto defIt = definitions_.find(name);
		if (defIt != definitions_.end()) {
			for (auto& emitter : defIt->second.emitters) emitter.SetParameter(param, value);
		}

		// アクティブなパーティクルにも適用
		for (auto& particle : activeParticles_) {
			if (particle->GetDefinition().name == name) {
				particle->SetParameter(param, value);
			}
		}
	}

	///-------------------------------------------///
	/// 指定名のエフェクトの先頭エミッターの定義を取得する
	///-------------------------------------------///
	const ParticleDefinition* ParticleManager::GetDefinition(const std::string& name) const {
		auto it = definitions_.find(name);
		if (it != definitions_.end()) {
			return &it->second.emitters.front().settings;
		}
		return nullptr;
	}

	///-------------------------------------------///
	/// 指定名のエフェクトの定義が登録済みか確認する
	///-------------------------------------------///
	bool ParticleManager::HasDefinition(const std::string& name) const {
		return definitions_.find(name) != definitions_.end();
	}

	///-------------------------------------------///
	/// 指定名で稼働中のグループの生存粒子数を合計する
	///-------------------------------------------///
	uint32_t ParticleManager::GetActiveParticleCount(const std::string& name) const {
		uint32_t totalCount = 0;

		// vectorを線形探索して該当する名前のパーティクルをカウント
		for (const auto& particle : activeParticles_) {
			if (particle && particle->GetDefinition().name == name) {
				totalCount += particle->GetActiveParticleCount();
			}
		}

		return totalCount;
	}

	///-------------------------------------------///
	/// 登録済みエフェクトの名前を一覧で返す
	///-------------------------------------------///
	std::vector<std::string> ParticleManager::GetDefinitionNames() const {
		std::vector<std::string> names;
		names.reserve(definitions_.size());

		for (const auto& [name, def] : definitions_) {
			names.push_back(name);
		}

		return names;
	}

	///-------------------------------------------///
	/// 指定名で稼働中のグループ数を数える
	///-------------------------------------------///
	size_t ParticleManager::GetActiveGroupCount(const std::string& name) const {
		size_t count = 0;

		// vectorを線形探索して該当する名前のグループをカウント
		for (const auto& particle : activeParticles_) {
			if (particle && particle->GetDefinition().name == name) {
				++count;
			}
		}

		return count;
	}

	///-------------------------------------------///
	/// 管理中のグループと定義を解放する
	///-------------------------------------------///
	ParticleManager::~ParticleManager() {
		definitions_.clear();
		activeParticles_.clear();
	}

	///-------------------------------------------///
	/// JSON から定義を読み込み、新規登録または現行形式の定義を更新する
	///-------------------------------------------///
	void ParticleManager::LoadParticleDefinition(const std::string& jsonPath) {
		try {
			// UTF-8 のパスから JSON ファイルを開く。
			std::ifstream file(std::filesystem::path(std::u8string(jsonPath.begin(), jsonPath.end())));
			if (!file.is_open()) {
				assert(false && "Failed to open particle definition file");
				return;
			}

			// JSONをパース
			nlohmann::json j;
			file >> j;
			file.close();

			// JSONからParticleDefinitionを生成
			auto def = ParticleEffectDefinition::FromJson(j);
			const auto existing = definitions_.find(def.name);
			if (existing == definitions_.end()) {
				const auto name = def.name;
				definitions_.emplace(name, std::move(def));
			} else if (!existing->second.legacy && !def.legacy) {
				// Editor での保存後に再ロードした定義を次の発生に使う。
				existing->second = std::move(def);
			}

		} catch (const std::exception& e) {
			// 読み込みや変換に失敗した場合はアサートで知らせる。
			assert(false && "Failed to parse particle definition JSON");
			e;
		}
	}

	///-------------------------------------------///
	/// 指定名で単一エミッターの定義を登録する
	///-------------------------------------------///
	void ParticleManager::AddParticleDefinition(const std::string& name, const ParticleDefinition& definition) {
		auto effect = ParticleEffectDefinition::FromLegacy(definition);
		effect.name = name;
		definitions_[name] = std::move(effect);
	}

	///-------------------------------------------///
	/// 指定名の定義からグループを生成し、管理中のグループを指すポインターを返す
	///-------------------------------------------///
	ParticleGroup* ParticleManager::Emit(const std::string& name, const Vector3& translate) {
		// 定義が存在するか確認
		auto it = definitions_.find(name);
		if (it == definitions_.end()) {
			return nullptr; // 定義が見つからない
		}

		return Emit(it->second, translate).get();
	}

	///-------------------------------------------///
	/// 指定名の定義に初期スケール・回転を反映して生成し、弱参照を返す
	///-------------------------------------------///
	std::weak_ptr<ParticleGroup> ParticleManager::Emit(const std::string& name, const Vector3& translate,
		const Vector3& scale, const std::optional<Vector3>& initialRotation) {
		const auto it = definitions_.find(name);
		if (it == definitions_.end()) return {};

		// 元の定義を複製し、今回の発生にだけ指定のスケールと回転を適用する。
		auto effect = it->second;
		for (auto& emitter : effect.emitters) {
			auto& appearance = emitter.settings.appearance;
			appearance.startScaleMin = appearance.startScaleMin * scale;
			appearance.startScaleMax = appearance.startScaleMax * scale;
			appearance.endScale = appearance.endScale * scale;
			if (initialRotation) {
				// バーストは初期化中に発生するため、生成前に姿勢を設定する。
				auto& rotation = emitter.settings.rotation;
				rotation.randomInitialRotation = false;
				rotation.initialRotationMin = *initialRotation;
				rotation.initialRotationMax = *initialRotation;
			}
		}
		return Emit(effect, translate);
	}

	///-------------------------------------------///
	/// 指定した定義と位置でグループを作り、管理一覧に追加する
	///-------------------------------------------///
	std::shared_ptr<ParticleGroup> ParticleManager::Emit(const ParticleEffectDefinition& effect, const Vector3& translate) {
		auto particleGroup = std::make_shared<ParticleGroup>();
		particleGroup->Initialize(translate, effect);

		// 生成したグループを管理一覧に登録し、所有権を保持する。
		activeParticles_.push_back(particleGroup);
		return particleGroup;
	}

	///-------------------------------------------///
	/// 終了したグループを取り除き、稼働中のグループを更新する
	///-------------------------------------------///
	void ParticleManager::Update() {
		// 完了したパーティクルを削除
		activeParticles_.erase(
			std::remove_if(activeParticles_.begin(), activeParticles_.end(),
				[](const auto& particle) {
					return particle->IsFinish();
				}),
			activeParticles_.end()
		);

		// アクティブなパーティクルを更新
		for (auto& particle : activeParticles_) {
			particle->Update();
		}
	}

	///-------------------------------------------///
	/// 稼働中のグループの描画を呼び出す
	///-------------------------------------------///
	void ParticleManager::Draw(BlendMode mode) {
		for (auto& particle : activeParticles_) {
			particle->Draw(mode);
		}
	}

	///-------------------------------------------///
	/// 指定名で発生したグループをすべて停止する
	///-------------------------------------------///
	void ParticleManager::StopParticle(const std::string& name) {
		// アクティブなパーティクルから該当する名前のものを全て停止
		for (auto& particle : activeParticles_) {
			if (particle->GetDefinition().name == name) {
				particle->Stop();
			}
		}
	}

	///-------------------------------------------///
	/// 指定名の定義と、同名で稼働中のグループを取り除く
	///-------------------------------------------///
	void ParticleManager::RemoveParticleDefinition(const std::string& name) {
		// 定義から削除
		definitions_.erase(name);

		// アクティブなパーティクルからも該当するものを削除
		activeParticles_.erase(
			std::remove_if(activeParticles_.begin(), activeParticles_.end(),
				[&name](const auto& particle) {
					return particle->GetDefinition().name == name;
				}),
			activeParticles_.end()
		);
	}

	///-------------------------------------------///
	/// 稼働中のグループをすべて解放する
	///-------------------------------------------///
	void ParticleManager::RemoveAllParticles() {
		activeParticles_.clear();
	}
}
