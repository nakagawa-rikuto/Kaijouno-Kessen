#pragma once
/// ===Include=== ///
#include "ParticleSetUp.h"
#include "ParticleDefinition.h"
#include "ParticleParameter.h"
#include "Engine/DataInfo/ParticleData.h"
// c++
#include <vector>
#include <random>
#include <memory>
#include <optional>

namespace MiiEngine {
	///=====================================================/// 
	/// パーティクルのグループ
	///=====================================================///
	class ParticleGroup {
	public:

		ParticleGroup() = default;
		~ParticleGroup();

		/// <summary>
		/// 初期化処理
		/// </summary>
		/// <param name="translate">発生位置</param>
		/// <param name="definition">パーティクル定義</param>
		void Initialize(const Vector3& translate, const ParticleDefinition& definition);
		void Initialize(const Vector3& translate, const ParticleEffectDefinition& effect, std::optional<uint32_t> seed = std::nullopt);

		/// <summary>
		/// 更新処理
		/// </summary>
		void Update();

		/// <summary>
		/// 描画処理
		/// </summary>
		/// <param name="mode">描画時の合成（ブレンド）モードを指定します。</param>
		void Draw(BlendMode mode = BlendMode::kBlendModeAdd);

		/// <summary>
		/// 停止処理
		/// </summary>
		void Stop();

		/// <summary>
		/// 生存しているかを判定する関数
		/// </summary>
		/// <returns>処理が完了している場合は true、そうでない場合は false を返します。</returns>
		bool IsFinish() const;

		/// <summary>
		/// 停止中かどうか
		/// </summary>
		/// <returns></returns>
		bool IsStopped() const;

	public: /// ===Setter=== ///

		/// <summary>
		/// テクスチャ設定
		/// </summary>
		void SetTexture(const std::string& fileName);

		/// <summary>
		/// パーティクル定義を設定（実行時変更用）
		/// </summary>
		void SetDefinition(const ParticleDefinition& definition);

		/// <summary>
		/// 実行時パラメータ変更（型安全版）
		/// </summary>
		/// <param name="param">変更するパラメータ</param>
		/// <param name="value">設定する値</param>
		void SetParameter(ParticleParameter param, float value);

		/// <summary>
		/// エミッタの位置を設定
		/// </summary>
		/// <param name="position">新しい位置</param>
		void SetEmitterPosition(const Vector3& position);

		/// <summary>
		/// エミッタの位置を移動(相対移動)
		/// </summary>
		/// <param name="offset">移動量</param>
		void MoveEmitterPosition(const Vector3& offset);

		/// <summary>
		/// エミッターの回転を設定します。
		/// </summary>
		/// <param name="rotate">設定する回転ベクトル。const Vector3& で参照渡しされます。</param>
		void SetEmitterRotate(const Vector3& rotate);

	public: /// ===Getter=== ///

		/// <summary>
		/// 現在のパーティクル定義を取得
		/// </summary>
		const ParticleDefinition& GetDefinition() const;

		/// <summary>
		/// アクティブなパーティクル数を取得
		/// </summary>
		uint32_t GetActiveParticleCount() const;

		/// <summary>
		/// エミッタの現在位置を取得
		/// </summary>
		const Vector3& GetEmitterPosition() const;

	private:

		struct Lifetime {
			float age;
			float duration;
		};

		std::unique_ptr<ParticleSetUp> renderer_;
		std::vector<std::unique_ptr<ParticleGroup>> emitters_;
		std::optional<ParticleEmitterDefinition> emitter_;
		bool isEffect_ = false;
		std::vector<Lifetime> lifetimes_;
		std::vector<ParticleStep> pendingSteps_;
		size_t pendingStepCount_ = 0;
		ParticleDefinition definition_;
		std::mt19937 randomEngine_;
		Vector3 emitterPosition_{};
		Vector3 emitterRotation_{};
		Vector3 previousEmitterPosition_{};
		Vector3 previousEmitterRotation_{};
		uint32_t capacity_ = 0;
		float frequencyTimer_ = 0.0f;
		float fractionalEmission_ = 0.0f;
		float trajectoryTimer_ = 0.0f;
		bool hasEmitted_ = false;
		bool isStopped_ = false;

		void InitializeEmitter(const Vector3& translate, const ParticleDefinition& definition, std::optional<uint32_t> seed);
		ParticleData MakeParticle();
		uint32_t GetEmissionCount(float deltaTime);
		ParticleStepConstants MakeStepConstants(float deltaTime);
	};
}
