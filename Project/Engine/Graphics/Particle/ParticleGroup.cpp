#include "ParticleGroup.h"
#include "ParticleFactory.h"
#include "Engine/Camera/Base/CameraCommon.h"
#include "Math/MatrixMath.h"
#include "Math/TransformationMath.h"
#include "Math/sMath.h"
#include "Service/Camera.h"
#include "Service/DeltaTime.h"
#include "Service/GraphicsResourceGetter.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace MiiEngine {
    ParticleGroup::~ParticleGroup() = default;

    void ParticleGroup::Initialize(const Vector3& translate, const ParticleDefinition& definition) {
        InitializeEmitter(translate, definition, std::nullopt);
    }

    void ParticleGroup::Initialize(const Vector3& translate, const ParticleEffectDefinition& effect,
        std::optional<uint32_t> seed) {
        if (effect.legacy) {
            InitializeEmitter(translate, effect.emitters.front().settings, seed);
            definition_.name = effect.name;
            return;
        }
        isEffect_ = true;
        definition_.name = effect.name;
        emitterPosition_ = translate;
        for (const auto& emitter : effect.emitters) {
            if (!emitter.enabled) continue;

            auto child = std::make_unique<ParticleGroup>();
            child->emitter_ = emitter;
            child->InitializeEmitter(translate, emitter.settings, seed);
            emitters_.push_back(std::move(child));
            if (seed) ++*seed;
        }
    }

    void ParticleGroup::InitializeEmitter(const Vector3& translate, const ParticleDefinition& definition,
        std::optional<uint32_t> seed) {
        definition_ = definition;
        randomEngine_.seed(seed ? *seed : std::random_device{}());
        constexpr uint32_t kMaxDispatchParticles = D3D12_CS_DISPATCH_MAX_THREAD_GROUPS_PER_DIMENSION * 64u;
        capacity_ = (std::min)(definition_.maxInstance, kMaxDispatchParticles);
        emitterPosition_ = previousEmitterPosition_ = translate;
        renderer_ = std::make_unique<ParticleSetUp>();
        renderer_->Initialize(definition_.modelName, (std::max)(capacity_, 1u), definition_.shape);
        if (!definition_.appearance.texturePath.empty()) {
            SetTexture(definition_.appearance.texturePath);
        }
        Update();
    }

    void ParticleGroup::Update() {
        if (isEffect_) {
            for (const auto& emitter : emitters_) emitter->Update();
            return;
        }
        if (isStopped_) {
            lifetimes_.clear();
            pendingStepCount_ = 0;
            return;
        }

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

            for (uint32_t index = 0; index < spawnCount; ++index) {
                const auto particle = MakeParticle();
                if (particle.lifeTime > 0.0f) {
                    lifetimes_.push_back({ deltaTime, particle.lifeTime });
                    step.sources.push_back(ParticleStep::kSpawn | static_cast<uint32_t>(step.spawns.size()));
                    step.spawns.push_back(particle);
                }
            }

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
        previousEmitterPosition_ = emitterPosition_;
        previousEmitterRotation_ = emitterRotation_;
    }

    void ParticleGroup::Draw(BlendMode mode) {
        if (isEffect_) {
            for (const auto& emitter : emitters_) emitter->Draw(mode);
            return;
        }
        if (isStopped_ || lifetimes_.empty()) {
            return;
        }

        for (size_t index = 0; index < pendingStepCount_; ++index) {
            renderer_->Simulate(pendingSteps_[index]);
        }
        pendingStepCount_ = 0;

        Matrix4x4 viewProjection{};
        Vector3 cameraRotation{};
        if (const auto* camera = Service::Camera::GetActiveCamera()) {
            viewProjection = camera->GetViewProjectionMatrix();
            if (emitter_ ? emitter_->billboard : definition_.shape == shapeType::kNone) {
                cameraRotation = Math::QuaternionToEuler(camera->GetRotate());
            }
        } else {
            const auto view = Math::Inverse4x4(Math::MakeAffineEulerMatrix(
                { 1.0f, 1.0f, 1.0f }, { std::numbers::pi_v<float> / 3.0f, std::numbers::pi_v<float>, 0.0f },
                { 0.0f, 23.0f, 10.0f }));
            const auto projection = Math::MakePerspectiveFovMatrix(0.45f,
                static_cast<float>(Service::GraphicsResourceGetter::GetWindowWidth()) /
                static_cast<float>(Service::GraphicsResourceGetter::GetWindowHeight()), 0.1f, 100.0f);
            viewProjection = Multiply(view, projection);
        }
        renderer_->Draw(GetActiveParticleCount(), emitter_ ? emitter_->blend : mode, viewProjection, cameraRotation);
    }

    void ParticleGroup::Stop() {
        isStopped_ = true;
        for (const auto& emitter : emitters_) emitter->Stop();
    }

    bool ParticleGroup::IsFinish() const {
        if (isEffect_) {
            return std::ranges::all_of(emitters_, [](const auto& emitter) { return emitter->IsFinish(); });
        }
        return lifetimes_.empty() && (isStopped_ || (definition_.emission.isBurst && hasEmitted_));
    }

    bool ParticleGroup::IsStopped() const { return isStopped_; }

    // テクスチャ設定
    void ParticleGroup::SetTexture(const std::string& fileName) {
        for (const auto& emitter : emitters_) emitter->SetTexture(fileName);
        if (renderer_) {
            renderer_->SetTexture(fileName);
        }
    }
    // パーティクル定義設定
    void ParticleGroup::SetDefinition(const ParticleDefinition& definition) {
        definition_ = definition;

        // テクスチャも更新
        if (!definition_.appearance.texturePath.empty()) {
            SetTexture(definition_.appearance.texturePath);
        }
    }
    // パラメーター変更
    void ParticleGroup::SetParameter(ParticleParameter param, float value) {
        definition_.SetParameter(param, value);
        if (emitter_) emitter_->SetParameter(param, value);
        for (const auto& emitter : emitters_) emitter->SetParameter(param, value);
    }

    void ParticleGroup::SetEmitterPosition(const Vector3& position) {
        emitterPosition_ = position;
        for (const auto& emitter : emitters_) emitter->SetEmitterPosition(position);
    }

    void ParticleGroup::MoveEmitterPosition(const Vector3& offset) {
        SetEmitterPosition(emitterPosition_ + offset);
    }

    void ParticleGroup::SetEmitterRotate(const Vector3& rotate) {
        emitterRotation_ = rotate;
        for (const auto& emitter : emitters_) emitter->SetEmitterRotate(rotate);
    }

    const ParticleDefinition& ParticleGroup::GetDefinition() const { return definition_; }

    uint32_t ParticleGroup::GetActiveParticleCount() const {
        uint32_t count = static_cast<uint32_t>(lifetimes_.size());
        for (const auto& emitter : emitters_) count += emitter->GetActiveParticleCount();
        return count;
    }

    const Vector3& ParticleGroup::GetEmitterPosition() const { return emitterPosition_; }

    ParticleData ParticleGroup::MakeParticle() {
        auto particle = ParticleFactory::CreateParticle(definition_, randomEngine_, emitterPosition_);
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

    uint32_t ParticleGroup::GetEmissionCount(float deltaTime) {
        const uint32_t available = capacity_ - GetActiveParticleCount();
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

        const auto& emission = definition_.emission;
        if (emission.isBurst) {
            if (hasEmitted_) {
                return 0;
            }
            hasEmitted_ = true;
            return (std::min)(emission.burstCount, available);
        }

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
        if (frequencyTimer_ >= emission.frequency) {
            frequencyTimer_ = 0.0f;
            const float count = emission.emissionRate * emission.frequency;
            if (count > 0.0f) {
                return static_cast<uint32_t>((std::min)(count, static_cast<float>(available)));
            }
        }
        return 0;
    }

    ParticleStepConstants ParticleGroup::MakeStepConstants(float deltaTime) {
        const auto& appearance = definition_.appearance;
        const auto& motion = definition_.advanced.motion;
        const auto& rotation = definition_.rotation;
        using Flag = ParticleStepConstants::Flag;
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

        step.acceleration = definition_.physics.acceleration;
        step.gravity = definition_.physics.gravity;
        step.damping = (emitter_ || motion.enableVelocityDamping) ? motion.velocityDamping : 1.0f;
        if (emitter_ || motion.followEmitter) {
            step.followOffset = (emitterPosition_ - previousEmitterPosition_) * motion.followStrength;
        }
        if (emitter_ || motion.enableBillboardRotation) step.billboardSpeed = motion.billboardRotationSpeed;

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
        step.rotationMin = rotation.rotationSpeedMin;
        step.rotationMax = rotation.rotationSpeedMax;
        step.startColor = appearance.startColor;
        step.endColor = appearance.endColor;
        step.startScale = (appearance.startScaleMin + appearance.startScaleMax) * 0.5f;
        step.endScale = appearance.endScale;
        return step;
    }
}
