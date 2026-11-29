#include "ParticleManager.h"
// c++
#include <fstream>
#include <filesystem>
#include <cassert>

namespace MiiEngine {
	///-------------------------------------------/// 
	/// デストラクタ
	///-------------------------------------------///
	ParticleManager::~ParticleManager() {
		definitions_.clear();
		activeParticles_.clear();
	}

	///-------------------------------------------/// 
	/// パーティクル定義の追加（JSONから）
	///-------------------------------------------///
	void ParticleManager::LoadParticleDefinition(const std::string& jsonPath) {
		try {
			// ファイルを開く
			std::ifstream file(std::filesystem::path(std::u8string(jsonPath.begin(), jsonPath.end())));
			// ファイルが開けなかった場合のエラーチェック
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
			// エラーハンドリング（ログ出力など）
			assert(false && "Failed to parse particle definition JSON");
			e;
		}
	}

	///-------------------------------------------/// 
	/// パーティクル定義の追加（直接指定）
	///-------------------------------------------///
	void ParticleManager::AddParticleDefinition(const std::string& name, const ParticleDefinition& definition) {
		auto effect = ParticleEffectDefinition::FromLegacy(definition);
		effect.name = name;
		definitions_[name] = std::move(effect);
	}

	///-------------------------------------------/// 
	/// 発生
	///-------------------------------------------///
	ParticleGroup* ParticleManager::Emit(const std::string& name, const Vector3& translate) {
		// 定義が存在するか確認
		auto it = definitions_.find(name);
		if (it == definitions_.end()) {
			return nullptr; // 定義が見つからない
		}

		return Emit(it->second, translate).get();
	}

	std::weak_ptr<ParticleGroup> ParticleManager::Emit(const std::string& name, const Vector3& translate,
		const Vector3& scale, const std::optional<Vector3>& initialRotation) {
		const auto it = definitions_.find(name);
		if (it == definitions_.end()) return {};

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

	std::shared_ptr<ParticleGroup> ParticleManager::Emit(const ParticleEffectDefinition& effect, const Vector3& translate) {
		auto particleGroup = std::make_shared<ParticleGroup>();
		particleGroup->Initialize(translate, effect);
		activeParticles_.push_back(particleGroup);
		return particleGroup;
	}

	///-------------------------------------------/// 
	/// 全てのParticleの更新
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
	/// 全てのParticleの描画
	///-------------------------------------------///
	void ParticleManager::Draw(BlendMode mode) {
		for (auto& particle : activeParticles_) {
			particle->Draw(mode);
		}
	}

	///-------------------------------------------/// 
	/// 停止処理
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
	/// パーティクル削除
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
	/// 全てのパーティクルを削除
	///-------------------------------------------///
	void ParticleManager::RemoveAllParticles() {
		activeParticles_.clear();
	}

	///-------------------------------------------/// 
	/// テクスチャ設定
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
	/// パラメータ設定（型安全版）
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
	/// 情報取得
	///-------------------------------------------///
	const ParticleDefinition* ParticleManager::GetDefinition(const std::string& name) const {
		auto it = definitions_.find(name);
		if (it != definitions_.end()) {
			return &it->second.emitters.front().settings;
		}
		return nullptr;
	}

	///-------------------------------------------/// 
	/// パーティクル定義が登録されているか確認
	///-------------------------------------------///
	bool ParticleManager::HasDefinition(const std::string& name) const {
		return definitions_.find(name) != definitions_.end();
	}

	///-------------------------------------------/// 
	/// アクティブなパーティクル数を取得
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
	/// 登録されているパーティクル定義の一覧を取得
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
	/// アクティブなパーティクルグループ数を取得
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
}
