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
		/// <summary>
		/// 粒子グループを初期化前の状態にする。
		/// </summary>
		ParticleGroup() = default;

		/// <summary>
		/// 描画リソースと子エミッターを解放する。
		/// </summary>
		~ParticleGroup();

		/// <summary>
		/// 指定位置に単一エミッターを初期化する。
		/// </summary>
		/// <param name="translate">発生位置</param>
		/// <param name="definition">パーティクル定義</param>
		void Initialize(const Vector3& translate, const ParticleDefinition& definition);

		/// <summary>
		/// エフェクト定義から有効なエミッターを作り、位置と乱数シードを設定する。
		/// </summary>
		void Initialize(const Vector3& translate, const ParticleEffectDefinition& effect, std::optional<uint32_t> seed = std::nullopt);

		/// <summary>
		/// 粒子の寿命と発生を進め、GPU で実行する次の更新データを準備する。
		/// </summary>
		void Update();

		/// <summary>
		/// 保留中の GPU 更新を実行し、カメラの行列を使って生存粒子を描画する。
		/// </summary>
		/// <param name="mode">描画時の合成（ブレンド）モードを指定します。</param>
		void Draw(BlendMode mode = BlendMode::kBlendModeAdd);

		/// <summary>
		/// グループと子エミッターの発生・描画を停止する。
		/// </summary>
		void Stop();

		/// <summary>
		/// グループを管理一覧から取り除ける状態か判定する。
		/// </summary>
		/// <returns>処理が完了している場合は true、そうでない場合は false を返します。</returns>
		bool IsFinish() const;

		/// <summary>
		/// グループに停止が指示されているかを返す。
		/// </summary>
		/// <returns></returns>
		bool IsStopped() const;

	public: /// ===Setter=== ///
		/// <summary>
		/// 描画リソースと子エミッターのテクスチャを指定名で設定する。
		/// </summary>
		void SetTexture(const std::string& fileName);

		/// <summary>
		/// 粒子の定義を差し替え、テクスチャが指定されていれば反映する。
		/// </summary>
		void SetDefinition(const ParticleDefinition& definition);

		/// <summary>
		/// パラメータの値を現在の定義、更新モジュール、子エミッターに反映する。
		/// </summary>
		/// <param name="param">変更するパラメータ</param>
		/// <param name="value">設定する値</param>
		void SetParameter(ParticleParameter param, float value);

		/// <summary>
		/// エミッターと子エミッターの発生位置を設定する。
		/// </summary>
		/// <param name="position">新しい位置</param>
		void SetEmitterPosition(const Vector3& position);

		/// <summary>
		/// 現在の発生位置に指定した移動量を加える。
		/// </summary>
		/// <param name="offset">移動量</param>
		void MoveEmitterPosition(const Vector3& offset);

		/// <summary>
		/// エミッターと子エミッターの回転を設定する。
		/// </summary>
		/// <param name="rotate">設定する回転ベクトル。const Vector3& で参照渡しされます。</param>
		void SetEmitterRotate(const Vector3& rotate);

	public: /// ===Getter=== ///
		/// <summary>
		/// 現在の粒子定義への読み取り専用参照を返す。
		/// </summary>
		const ParticleDefinition& GetDefinition() const;

		/// <summary>
		/// グループと子エミッターの生存粒子数を合計する。
		/// </summary>
		uint32_t GetActiveParticleCount() const;

		/// <summary>
		/// エミッターの現在の発生位置を返す。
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

		/// <summary>
		/// 容量と乱数生成器を設定し、単一エミッターの描画リソースを用意する。
		/// </summary>
		void InitializeEmitter(const Vector3& translate, const ParticleDefinition& definition, std::optional<uint32_t> seed);

		/// <summary>
		/// 粒子を生成し、軌跡モードではエミッターの回転を適用する。
		/// </summary>
		ParticleData MakeParticle();

		/// <summary>
		/// 発生方式・経過時間・空き容量に応じて、今回の発生数を求める。
		/// </summary>
		uint32_t GetEmissionCount(float deltaTime);

		/// <summary>
		/// 物理・見た目・回転・追従の設定を GPU 更新用の定数にまとめる。
		/// </summary>
		ParticleStepConstants MakeStepConstants(float deltaTime);
	};
}
