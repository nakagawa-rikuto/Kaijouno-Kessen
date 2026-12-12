///===Include===///
// 対応するヘッダー
#include "ParticleGroup.h"
// 関連ヘッダー
#include "ParticleFactory.h"
// エンジン
#include "Engine/Camera/Base/CameraCommon.h"
// 数学
#include "Math/MatrixMath.h"
#include "Math/TransformationMath.h"
#include "Math/sMath.h"
// サービス
#include "Service/Camera.h"
#include "Service/DeltaTime.h"
#include "Service/GraphicsResourceGetter.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>
#include <numbers>

namespace MiiEngine {
    ///-------------------------------------------///
    /// 描画リソースと子エミッターを解放する
    ///-------------------------------------------///
    ParticleGroup::~ParticleGroup() = default;

    ///-------------------------------------------///
    /// 描画リソースと子エミッターのテクスチャを指定名で設定する
    ///-------------------------------------------///
    void ParticleGroup::SetTexture(const std::string& fileName) {
        for (const auto& emitter : emitters_) emitter->SetTexture(fileName);
        if (renderer_) {
            renderer_->SetTexture(fileName);
        }
    }

    ///-------------------------------------------///
    /// 粒子の定義を差し替え、テクスチャが指定されていれば反映する
    ///-------------------------------------------///
    void ParticleGroup::SetDefinition(const ParticleDefinition& definition) {
        definition_ = definition;

        // テクスチャも更新
        if (!definition_.appearance.texturePath.empty()) {
            SetTexture(definition_.appearance.texturePath);
        }
    }

    ///-------------------------------------------///
    /// パラメータの値を現在の定義、更新モジュール、子エミッターに反映する
    ///-------------------------------------------///
    void ParticleGroup::SetParameter(ParticleParameter param, float value) {
        definition_.SetParameter(param, value);
        if (emitter_) emitter_->SetParameter(param, value);
        for (const auto& emitter : emitters_) emitter->SetParameter(param, value);
    }

    ///-------------------------------------------///
    /// エミッターと子エミッターの発生位置を設定する
    ///-------------------------------------------///
    void ParticleGroup::SetEmitterPosition(const Vector3& position) {
        emitterPosition_ = position;
        for (const auto& emitter : emitters_) emitter->SetEmitterPosition(position);
    }

    ///-------------------------------------------///
    /// エミッターと子エミッターの回転を設定する
    ///-------------------------------------------///
    void ParticleGroup::SetEmitterRotate(const Vector3& rotate) {
        emitterRotation_ = rotate;
        for (const auto& emitter : emitters_) emitter->SetEmitterRotate(rotate);
    }

    ///-------------------------------------------///
    /// グループを管理一覧から取り除ける状態か判定する
    ///-------------------------------------------///
    bool ParticleGroup::IsFinish() const {
        if (isEffect_) {
            return std::ranges::all_of(emitters_, [](const auto& emitter) { return emitter->IsFinish(); });
        }
        return lifetimes_.empty() && (isStopped_ || (definition_.emission.isBurst && hasEmitted_));
    }

    ///-------------------------------------------///
    /// グループに停止が指示されているかを返す
    ///-------------------------------------------///
    bool ParticleGroup::IsStopped() const { return isStopped_; }

    ///-------------------------------------------///
    /// 現在の粒子定義への読み取り専用参照を返す
    ///-------------------------------------------///
    const ParticleDefinition& ParticleGroup::GetDefinition() const { return definition_; }

    ///-------------------------------------------///
    /// グループと子エミッターの生存粒子数を合計する
    ///-------------------------------------------///
    uint32_t ParticleGroup::GetActiveParticleCount() const {
        uint32_t count = static_cast<uint32_t>(lifetimes_.size());
        for (const auto& emitter : emitters_) count += emitter->GetActiveParticleCount();
        return count;
    }

    ///-------------------------------------------///
    /// エミッターの現在の発生位置を返す
    ///-------------------------------------------///
    const Vector3& ParticleGroup::GetEmitterPosition() const { return emitterPosition_; }

    ///-------------------------------------------///
    /// 発生方式・経過時間・空き容量に応じて、今回の発生数を求める
    ///-------------------------------------------///
    uint32_t ParticleGroup::GetEmissionCount(float deltaTime) {
        const uint32_t available = capacity_ - GetActiveParticleCount();

        // 軌跡では発生間隔に達し、前回の位置から移動している場合に発生させる。
        if (definition_.advanced.isTrajectoryParticle) {
            trajectoryTimer_ += deltaTime;
            if (trajectoryTimer_ >= definition_.advanced.trailSpacing) {
                trajectoryTimer_ = 0.0f;
                const int count = definition_.advanced.emissionPattern.particlesPerEmit;
                if (count > 0 && Length(emitterPosition_ - previousEmitterPosition_) > 0.01f) {
                    return (std::min)(static_cast<uint32_t>(count), available);
                }
            }
            return 0;
        }

        // バーストでは上限に収まる粒子を一度だけ発生させる。
        const auto& emission = definition_.emission;
        if (emission.isBurst) {
            if (hasEmitted_) {
                return 0;
            }
            hasEmitted_ = true;
            return (std::min)(emission.burstCount, available);
        }

        // 連続発生の時間を積算し、新形式では端数を次の更新に持ち越す。
        frequencyTimer_ += deltaTime;
        if (emitter_) {
            const float interval = (std::max)(emission.frequency, 0.001f);
            if (frequencyTimer_ < interval) return 0;

            const float remainder = std::fmod(frequencyTimer_, interval);
            const float budget = std::clamp(emission.emissionRate, 0.0f, 10000.0f) *
                (frequencyTimer_ - remainder) + fractionalEmission_;
            frequencyTimer_ = remainder;

            const float whole = std::floor(budget);
            fractionalEmission_ = budget - whole;
            return static_cast<uint32_t>((std::min)(whole, static_cast<float>(available)));
        }

        // 旧形式では間隔を満たした時点で、その間隔分の粒子を発生させる。
        if (frequencyTimer_ >= emission.frequency) {
            frequencyTimer_ = 0.0f;
            const float count = emission.emissionRate * emission.frequency;
            if (count > 0.0f) {
                return static_cast<uint32_t>((std::min)(count, static_cast<float>(available)));
            }
        }
        return 0;
    }

    ///-------------------------------------------///
    /// 指定位置に単一エミッターを初期化する
    ///-------------------------------------------///
    void ParticleGroup::Initialize(const Vector3& translate, const ParticleDefinition& definition) {
        InitializeEmitter(translate, definition, std::nullopt);
    }

    ///-------------------------------------------///
    /// エフェクト定義から有効なエミッターを作り、位置と乱数シードを設定する
    ///-------------------------------------------///
    void ParticleGroup::Initialize(const Vector3& translate, const ParticleEffectDefinition& effect,
        std::optional<uint32_t> seed) {
        // 旧形式の定義では単一のエミッターとして初期化する。
        if (effect.legacy) {
            InitializeEmitter(translate, effect.emitters.front().settings, seed);
            definition_.name = effect.name;
            return;
        }
        isEffect_ = true;
        definition_.name = effect.name;
        emitterPosition_ = translate;

        // 有効な定義だけを子エミッターに展開し、固定シード指定時は子ごとにずらす。
        for (const auto& emitter : effect.emitters) {
            if (!emitter.enabled) continue;

            auto child = std::make_unique<ParticleGroup>();
            child->emitter_ = emitter;
            child->InitializeEmitter(translate, emitter.settings, seed);
            emitters_.push_back(std::move(child));
            if (seed) ++*seed;
        }
    }

    ///-------------------------------------------///
    /// 容量と乱数生成器を設定し、単一エミッターの描画リソースを用意する
    ///-------------------------------------------///
    void ParticleGroup::InitializeEmitter(const Vector3& translate, const ParticleDefinition& definition,
        std::optional<uint32_t> seed) {
        // 定義と乱数シードを設定し、GPU が一度に更新できる粒子数に容量を収める。
        definition_ = definition;
        randomEngine_.seed(seed ? *seed : std::random_device{}());
        constexpr uint32_t kMaxDispatchParticles = D3D12_CS_DISPATCH_MAX_THREAD_GROUPS_PER_DIMENSION * 64u;
        capacity_ = (std::min)(definition_.maxInstance, kMaxDispatchParticles);
        emitterPosition_ = previousEmitterPosition_ = translate;

        // 形状とテクスチャに対応する描画リソースを初期化する。
        renderer_ = std::make_unique<ParticleSetUp>();
        renderer_->Initialize(definition_.modelName, (std::max)(capacity_, 1u), definition_.shape);
        if (!definition_.appearance.texturePath.empty()) {
            SetTexture(definition_.appearance.texturePath);
        }

        // バーストなどの初回更新を準備する。
        Update();
    }

    ///-------------------------------------------///
    /// 粒子の寿命と発生を進め、GPU で実行する次の更新データを準備する
    ///-------------------------------------------///
    void ParticleGroup::Update() {
        // エフェクト全体の更新は各子エミッターへ委ねる。
        if (isEffect_) {
            for (const auto& emitter : emitters_) emitter->Update();
            return;
        }

        // 停止中の単一エミッターは寿命と未処理の更新を消去する。
        if (isStopped_) {
            lifetimes_.clear();
            pendingStepCount_ = 0;
            return;
        }

        // 経過時間から発生数を求め、必要な場合だけ GPU 更新用の入力を準備する。
        const float deltaTime = Service::DeltaTime::GetDeltaTime();
        const uint32_t spawnCount = GetEmissionCount(deltaTime);
        if (!lifetimes_.empty() || spawnCount > 0) {
            if (pendingStepCount_ == pendingSteps_.size()) {
                pendingSteps_.emplace_back();
            }
            auto& step = pendingSteps_[pendingStepCount_];
            step.sources.clear();
            step.spawns.clear();

            // 生存順を詰め直し、半透明描画時も従来の発生順を維持する。
            uint32_t aliveCount = 0;
            const auto previousCount = static_cast<uint32_t>(lifetimes_.size());
            for (uint32_t source = 0; source < previousCount; ++source) {
                auto lifetime = lifetimes_[source];
                if (lifetime.age < lifetime.duration) {
                    lifetime.age += deltaTime;
                    lifetimes_[aliveCount++] = lifetime;
                    step.sources.push_back(source);
                }
            }
            lifetimes_.resize(aliveCount);

            // 有効な寿命の新規粒子を、生存粒子の後ろに追加する。
            for (uint32_t index = 0; index < spawnCount; ++index) {
                const auto particle = MakeParticle();
                if (particle.lifeTime > 0.0f) {
                    lifetimes_.push_back({ deltaTime, particle.lifeTime });
                    step.sources.push_back(ParticleStep::kSpawn | static_cast<uint32_t>(step.spawns.size()));
                    step.spawns.push_back(particle);
                }
            }

            // 更新対象があれば定数とモジュールを記録し、描画時の処理に積む。
            if (step.sources.empty()) {
                pendingStepCount_ = 0;
            } else {
                step.constants = MakeStepConstants(deltaTime);
                step.constants.count = static_cast<uint32_t>(step.sources.size());
                if (emitter_) {
                    auto& program = step.program;
                    program.count = static_cast<uint32_t>(emitter_->modules.size());
                    program.colorCount = static_cast<uint32_t>(emitter_->colorKeys.size());
                    program.scaleCount = static_cast<uint32_t>(emitter_->scaleKeys.size());
                    std::ranges::copy(emitter_->modules, program.modules.begin());
                    std::ranges::copy(emitter_->colorKeys, program.colorKeys.begin());
                    std::ranges::copy(emitter_->scaleKeys, program.scaleKeys.begin());
                }
                ++pendingStepCount_;
            }
        }

        // 次のフレームで追従量を計算できるよう現在の位置と回転を保存する。
        previousEmitterPosition_ = emitterPosition_;
        previousEmitterRotation_ = emitterRotation_;
    }

    ///-------------------------------------------///
    /// 保留中の GPU 更新を実行し、カメラの行列を使って生存粒子を描画する
    ///-------------------------------------------///
    void ParticleGroup::Draw(BlendMode mode) {
        if (isEffect_) {
            for (const auto& emitter : emitters_) emitter->Draw(mode);
            return;
        }
        if (isStopped_ || lifetimes_.empty()) {
            return;
        }

        // 蓄積した更新を順に GPU へ送り、最後のバッファを描画に使う。
        for (size_t index = 0; index < pendingStepCount_; ++index) {
            renderer_->Simulate(pendingSteps_[index]);
        }
        pendingStepCount_ = 0;

        // アクティブカメラから参照行列とビルボード用の回転を取得する。
        Matrix4x4 viewProjection{};
        Vector3 cameraRotation{};
        if (const auto* camera = Service::Camera::GetActiveCamera()) {
            viewProjection = camera->GetViewProjectionMatrix();
            if (emitter_ ? emitter_->billboard : definition_.shape == shapeType::kNone) {
                cameraRotation = Math::QuaternionToEuler(camera->GetRotate());
            }
        } else {
            // アクティブカメラがない場合は既定の視点を使う。
            const auto view = Math::Inverse4x4(Math::MakeAffineEulerMatrix(
                { 1.0f, 1.0f, 1.0f }, { std::numbers::pi_v<float> / 3.0f, std::numbers::pi_v<float>, 0.0f },
                { 0.0f, 23.0f, 10.0f }));
            const auto projection = Math::MakePerspectiveFovMatrix(0.45f,
                static_cast<float>(Service::GraphicsResourceGetter::GetWindowWidth()) /
                static_cast<float>(Service::GraphicsResourceGetter::GetWindowHeight()), 0.1f, 100.0f);
            viewProjection = Multiply(view, projection);
        }

        // 生存粒子数と指定されたブレンドモードで描画する。
        renderer_->Draw(GetActiveParticleCount(), emitter_ ? emitter_->blend : mode, viewProjection, cameraRotation);
    }

    ///-------------------------------------------///
    /// グループと子エミッターの発生・描画を停止する
    ///-------------------------------------------///
    void ParticleGroup::Stop() {
        isStopped_ = true;
        for (const auto& emitter : emitters_) emitter->Stop();
    }

    ///-------------------------------------------///
    /// 現在の発生位置に指定した移動量を加える
    ///-------------------------------------------///
    void ParticleGroup::MoveEmitterPosition(const Vector3& offset) {
        SetEmitterPosition(emitterPosition_ + offset);
    }

    ///-------------------------------------------///
    /// 粒子を生成し、軌跡モードではエミッターの回転を適用する
    ///-------------------------------------------///
    ParticleData ParticleGroup::MakeParticle() {
        auto particle = ParticleFactory::CreateParticle(definition_, randomEngine_, emitterPosition_);

        // 軌跡モードでは発生点からのずれと速度をエミッターの向きに合わせる。
        if (definition_.advanced.isTrajectoryParticle) {
            const auto emitter = Math::EulerToQuaternion(emitterRotation_);
            particle.position = emitterPosition_ + Math::RotateVector(particle.position - emitterPosition_, emitter);
            particle.velocity = Math::RotateVector(particle.velocity, emitter);
            if (definition_.rotation.enableRotation) {
                particle.rotation = Math::QuaternionToEuler(Multiply(emitter, Math::EulerToQuaternion(particle.rotation)));
            }
        }
        return particle;
    }

    ///-------------------------------------------///
    /// 物理・見た目・回転・追従の設定を GPU 更新用の定数にまとめる
    ///-------------------------------------------///
    ParticleStepConstants ParticleGroup::MakeStepConstants(float deltaTime) {
        const auto& appearance = definition_.appearance;
        const auto& motion = definition_.advanced.motion;
        const auto& rotation = definition_.rotation;
        using Flag = ParticleStepConstants::Flag;

        // 使用する計算経路と、色・スケール・回転のフラグを設定する。
        ParticleStepConstants step{};
        step.deltaTime = deltaTime;
        if (emitter_) step.flags |= Flag::OrderedUpdate;
        if (appearance.useColorGradient) step.flags |= Flag::ColorGradient;
        if (appearance.useScaleAnimation) step.flags |= Flag::ScaleAnimation;
        if (rotation.enableRotation) step.flags |= Flag::Rotation;
        if ((emitter_ || rotation.enableRotation) && rotation.randomRotation) {
            step.flags |= Flag::RandomRotation;
            step.seed = static_cast<uint32_t>(randomEngine_());
        }

        // 加速度と減衰、エミッターの移動に伴う追従量を設定する。
        step.acceleration = definition_.physics.acceleration;
        step.gravity = definition_.physics.gravity;
        step.damping = (emitter_ || motion.enableVelocityDamping) ? motion.velocityDamping : 1.0f;
        if (emitter_ || motion.followEmitter) {
            step.followOffset = (emitterPosition_ - previousEmitterPosition_) * motion.followStrength;
        }
        if (emitter_ || motion.enableBillboardRotation) step.billboardSpeed = motion.billboardRotationSpeed;

        // エミッターの向きと前回からの回転差を、渦巻きと回転影響の計算に渡す。
        if (emitter_ || motion.enableSwirling || motion.useRotationInfluence) {
            step.emitterRotation = Math::EulerToQuaternion(emitterRotation_);
        }
        if (emitter_ || motion.enableSwirling) {
            step.flags |= Flag::Swirl;
            step.swirlingSpeed = motion.swirlingSpeed;
            step.expansionRate = motion.expansionRate;
        }
        if (emitter_ || motion.useRotationInfluence) {
            step.flags |= Flag::RotationInfluence;
            step.rotationInfluence = motion.rotationInfluence;
            step.rotationDelta = Multiply(step.emitterRotation,
                Math::Conjugate(Math::EulerToQuaternion(previousEmitterRotation_)));
        }

        // 回転速度の範囲と、色・スケールの開始値と終了値をまとめる。
        step.rotationMin = rotation.rotationSpeedMin;
        step.rotationMax = rotation.rotationSpeedMax;
        step.startColor = appearance.startColor;
        step.endColor = appearance.endColor;
        step.startScale = (appearance.startScaleMin + appearance.startScaleMax) * 0.5f;
        step.endScale = appearance.endScale;
        return step;
    }
}
