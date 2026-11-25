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
        definition_ = definition;
        randomEngine_.seed(std::random_device{}());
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
                ++pendingStepCount_;
            }
        }
        previousEmitterPosition_ = emitterPosition_;
        previousEmitterRotation_ = emitterRotation_;
    }

    void ParticleGroup::Draw(BlendMode mode) {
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
            if (definition_.shape == shapeType::kNone) {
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
        renderer_->Draw(GetActiveParticleCount(), mode, viewProjection, cameraRotation);
    }

    void ParticleGroup::Stop() { isStopped_ = true; }

    bool ParticleGroup::IsFinish() const {
        return lifetimes_.empty() && (isStopped_ || (definition_.emission.isBurst && hasEmitted_));
    }

    bool ParticleGroup::IsStopped() const { return isStopped_; }

    // テクスチャ設定
    void ParticleGroup::SetTexture(const std::string& fileName) {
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
        // 実行時にパラメータを変更
        switch (param) {
            // 物理パラメータ
        case ParticleParameter::Gravity:
            definition_.physics.gravity = value;
            break;
        case ParticleParameter::ExplosionRadiusX:
            definition_.physics.explosionRange.x = value;
            break;
        case ParticleParameter::ExplosionRadiusY:
            definition_.physics.explosionRange.y = value;
            break;
        case ParticleParameter::ExplosionRadiusZ:
            definition_.physics.explosionRange.z = value;
            break;
        case ParticleParameter::UpwardForce:
            definition_.physics.upwardForce = value;
            break;
        case ParticleParameter::AccelerationX:
            definition_.physics.acceleration.x = value;
            break;
        case ParticleParameter::AccelerationY:
            definition_.physics.acceleration.y = value;
            break;
        case ParticleParameter::AccelerationZ:
            definition_.physics.acceleration.z = value;
            break;

            // 発生パラメータ
        case ParticleParameter::EmissionRate:
            definition_.emission.emissionRate = value;
            break;
        case ParticleParameter::Frequency:
            definition_.emission.frequency = value;
            break;
        case ParticleParameter::LifetimeMin:
            definition_.emission.lifetimeMin = value;
            break;
        case ParticleParameter::LifetimeMax:
            definition_.emission.lifetimeMax = value;
            break;
        case ParticleParameter::BurstCount:
            definition_.emission.burstCount = static_cast<uint32_t>(value);
            break;

            // 見た目パラメータ
        case ParticleParameter::StartColorR:
            definition_.appearance.startColor.x = value;
            break;
        case ParticleParameter::StartColorG:
            definition_.appearance.startColor.y = value;
            break;
        case ParticleParameter::StartColorB:
            definition_.appearance.startColor.z = value;
            break;
        case ParticleParameter::StartColorA:
            definition_.appearance.startColor.w = value;
            break;
        case ParticleParameter::EndColorR:
            definition_.appearance.endColor.x = value;
            break;
        case ParticleParameter::EndColorG:
            definition_.appearance.endColor.y = value;
            break;
        case ParticleParameter::EndColorB:
            definition_.appearance.endColor.z = value;
            break;
        case ParticleParameter::EndColorA:
            definition_.appearance.endColor.w = value;
            break;

            // 回転パラメータ
        case ParticleParameter::RotationSpeedX:
            definition_.rotation.rotationSpeedMin.x = value;
            break;
        case ParticleParameter::RotationSpeedY:
            definition_.rotation.rotationSpeedMin.y = value;
            break;
        case ParticleParameter::RotationSpeedZ:
            definition_.rotation.rotationSpeedMin.z = value;
            break;

            // 速度パラメータ
        case ParticleParameter::VelocityMinX:
            definition_.physics.velocityMin.x = value;
            break;
        case ParticleParameter::VelocityMinY:
            definition_.physics.velocityMin.y = value;
            break;
        case ParticleParameter::VelocityMinZ:
            definition_.physics.velocityMin.z = value;
            break;
        case ParticleParameter::VelocityMaxX:
            definition_.physics.velocityMax.x = value;
            break;
        case ParticleParameter::VelocityMaxY:
            definition_.physics.velocityMax.y = value;
            break;
        case ParticleParameter::VelocityMaxZ:
            definition_.physics.velocityMax.z = value;
            break;
        }
    }
    void ParticleGroup::SetEmitterPosition(const Vector3& position) { emitterPosition_ = position; }
    void ParticleGroup::MoveEmitterPosition(const Vector3& offset) { emitterPosition_ += offset; }
    void ParticleGroup::SetEmitterRotate(const Vector3& rotate) { emitterRotation_ = rotate; }

    const ParticleDefinition& ParticleGroup::GetDefinition() const { return definition_; }

    uint32_t ParticleGroup::GetActiveParticleCount() const {
        return static_cast<uint32_t>(lifetimes_.size());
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
        if (appearance.useColorGradient) step.flags |= Flag::ColorGradient;
        if (appearance.useScaleAnimation) step.flags |= Flag::ScaleAnimation;
        if (rotation.enableRotation) step.flags |= Flag::Rotation;
        if (rotation.enableRotation && rotation.randomRotation) {
            step.flags |= Flag::RandomRotation;
            step.seed = static_cast<uint32_t>(randomEngine_());
        }

        step.acceleration = definition_.physics.acceleration;
        step.gravity = definition_.physics.gravity;
        step.damping = motion.enableVelocityDamping ? motion.velocityDamping : 1.0f;
        if (motion.followEmitter) {
            step.followOffset = (emitterPosition_ - previousEmitterPosition_) * motion.followStrength;
        }
        if (motion.enableBillboardRotation) step.billboardSpeed = motion.billboardRotationSpeed;

        if (motion.enableSwirling || motion.useRotationInfluence) {
            step.emitterRotation = Math::EulerToQuaternion(emitterRotation_);
        }
        if (motion.enableSwirling) {
            step.flags |= Flag::Swirl;
            step.swirlingSpeed = motion.swirlingSpeed;
            step.expansionRate = motion.expansionRate;
        }
        if (motion.useRotationInfluence) {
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
