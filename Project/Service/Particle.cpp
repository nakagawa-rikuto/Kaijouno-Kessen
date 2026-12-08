#include "Particle.h"
// Manager
#include "Engine/System/Managers/ParticleManager.h"
// Locator
#include "Locator.h"
// Definition
#include "Engine/Graphics/Particle/ParticleDefinition.h"
#include "Engine/Graphics/Particle/ParticleParameter.h"

namespace Service {
	///-------------------------------------------///
	/// JSON からエフェクト定義を読み込み、同名の定義を登録または更新する
	///-------------------------------------------///
	void Particle::LoadParticleDefinition(const std::string& jsonPath) {
		// ベースのディレクトリパス
		const std::string& baseDirectoryPath = "./Resource/Json/Particles";
		return Locator::GetParticleManager()->LoadParticleDefinition(baseDirectoryPath + "/" + jsonPath);
	}

	///-------------------------------------------///
	/// 指定名で単一エミッターの定義を登録する
	///-------------------------------------------///
	void Particle::AddParticleDefinition(const std::string& name, const MiiEngine::ParticleDefinition& definition) {
		Locator::GetParticleManager()->AddParticleDefinition(name, definition);
	}

	///-------------------------------------------///
	/// 指定名の定義と、同名で稼働中のグループを取り除く
	///-------------------------------------------///
	void Particle::RemoveParticleDefinition(const std::string& name) {
		Locator::GetParticleManager()->RemoveParticleDefinition(name);
	}

	///-------------------------------------------///
	/// 指定名の定義からグループを生成し、管理中のグループを指すポインターを返す
	///-------------------------------------------///
	MiiEngine::ParticleGroup* Particle::Emit(const std::string& name, const Vector3& translate) {
		return Locator::GetParticleManager()->Emit(name, translate);
	}

	///-------------------------------------------///
	/// 指定名の定義に初期スケール・回転を反映して生成し、弱参照を返す
	///-------------------------------------------///
	std::weak_ptr<MiiEngine::ParticleGroup> Particle::Emit(const std::string& name, const Vector3& translate,
		const Vector3& scale, const std::optional<Vector3>& initialRotation) {
		return Locator::GetParticleManager()->Emit(name, translate, scale, initialRotation);
	}

	///-------------------------------------------///
	/// 指定名の定義と稼働中のグループにテクスチャを設定する
	///-------------------------------------------///
	void Particle::SetTexture(const std::string& name, const std::string& textureName) {
		Locator::GetParticleManager()->SetTexture(name, textureName);
	}

	///-------------------------------------------///
	/// 指定名の定義と稼働中のグループにパラメータを設定する
	///-------------------------------------------///
	void Particle::SetParameter(const std::string& name, MiiEngine::ParticleParameter param, float value) {
		Locator::GetParticleManager()->SetParameter(name, param, value);
	}

	///-------------------------------------------///
	/// 指定名で発生したグループをすべて停止する
	///-------------------------------------------///
	void Particle::StopParticle(const std::string& name) {
		Locator::GetParticleManager()->StopParticle(name);
	}

	///-------------------------------------------///
	/// 稼働中のグループをすべて解放する
	///-------------------------------------------///
	void Particle::RemoveAllParticles() {
		Locator::GetParticleManager()->RemoveAllParticles();
	}

	///-------------------------------------------///
	/// 指定名のエフェクトの先頭エミッターの定義を取得する
	///-------------------------------------------///
	const MiiEngine::ParticleDefinition* Particle::GetDefinition(const std::string& name) {
		return Locator::GetParticleManager()->GetDefinition(name);
	}

	///-------------------------------------------///
	/// 指定名のエフェクトの定義が登録済みか確認する
	///-------------------------------------------///
	bool Particle::HasDefinition(const std::string& name) {
		return Locator::GetParticleManager()->HasDefinition(name);
	}

	///-------------------------------------------///
	/// 指定名で稼働中のグループの生存粒子数を合計する
	///-------------------------------------------///
	uint32_t Particle::GetActiveParticleCount(const std::string& name) {
		return Locator::GetParticleManager()->GetActiveParticleCount(name);
	}

	///-------------------------------------------///
	/// 登録済みエフェクトの名前を一覧で返す
	///-------------------------------------------///
	std::vector<std::string> Particle::GetDefinitionNames() {
		return Locator::GetParticleManager()->GetDefinitionNames();
	}

	///-------------------------------------------///
	/// 指定名で稼働中のグループ数を数える
	///-------------------------------------------///
	size_t Particle::GetActiveGroupCount(const std::string& name) {
		return Locator::GetParticleManager()->GetActiveGroupCount(name);
	}
}
