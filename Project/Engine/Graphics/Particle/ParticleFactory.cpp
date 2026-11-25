#include "ParticleFactory.h"
// Math
#include "Math/sMath.h"
// c++
#include <numbers>

namespace MiiEngine {
    ///-------------------------------------------/// 
    /// 単一パーティクル生成
    ///-------------------------------------------///
    ParticleData ParticleFactory::CreateParticle(
        const ParticleDefinition& definition,
        std::mt19937& randomEngine,
        const Vector3& position) {

        ParticleData particle;

        // スケールの設定
        particle.scale = GenerateRandomScale(definition, randomEngine);

        // 回転の初期化
        if (definition.rotation.randomInitialRotation) {
            particle.rotation = GenerateRandomInitialRotation(definition, randomEngine);
        } else {
            particle.rotation = definition.rotation.initialRotationMin;
        }

        // 位置の設定（爆発範囲を考慮）
        Vector3 offset = { 0.0f, 0.0f, 0.0f };
        if (definition.physics.explosionRange.x > 0.0f ||
            definition.physics.explosionRange.y > 0.0f ||
            definition.physics.explosionRange.z > 0.0f) {

            std::uniform_real_distribution<float> distX(-definition.physics.explosionRange.x, definition.physics.explosionRange.x);
            std::uniform_real_distribution<float> distY(-definition.physics.explosionRange.y, definition.physics.explosionRange.y);
            std::uniform_real_distribution<float> distZ(-definition.physics.explosionRange.z, definition.physics.explosionRange.z);

            offset = {
                distX(randomEngine),
                distY(randomEngine),
                distZ(randomEngine)
            };
        }
        particle.position = position + offset;

        // 速度の設定
        particle.velocity = GenerateRandomVelocity(definition, randomEngine, offset);

        // 色の設定
        particle.color = definition.appearance.startColor;

        // 寿命の設定
        particle.lifeTime = GenerateRandomLifetime(definition, randomEngine);
        particle.currentTime = 0.0f;

        return particle;
    }

    ///-------------------------------------------/// 
    /// ランダム速度生成
    ///-------------------------------------------///
    Vector3 ParticleFactory::GenerateRandomVelocity(
        const ParticleDefinition& definition,
        std::mt19937& randomEngine,
        const Vector3& position) {

        Vector3 velocity;

        if (definition.physics.useRandomVelocity) {
            // ランダム範囲内で速度を生成
            std::uniform_real_distribution<float> distX(
                definition.physics.velocityMin.x,
                definition.physics.velocityMax.x);
            std::uniform_real_distribution<float> distY(
                definition.physics.velocityMin.y,
                definition.physics.velocityMax.y);
            std::uniform_real_distribution<float> distZ(
                definition.physics.velocityMin.z,
                definition.physics.velocityMax.z);

            velocity = {
                distX(randomEngine),
                distY(randomEngine),
                distZ(randomEngine)
            };
        } else {
            // 爆発方向に基づく速度
            float rangeSum = definition.physics.explosionRange.x +
                definition.physics.explosionRange.y +
                definition.physics.explosionRange.z;

            if (rangeSum > 0.0f) {
                // 正規化されたオフセット位置から放射状の速度を計算
                Vector3 normalizedOffset = Normalize(position);

                // 速度の最大値の平均を使用
                float averageMaxVelocity = (definition.physics.velocityMax.x +
                    definition.physics.velocityMax.y +
                    definition.physics.velocityMax.z) / 3.0f;

                velocity = normalizedOffset * averageMaxVelocity;
            } else {
                velocity = definition.physics.velocityMin;
            }
        }

        // 上方向の力を追加
        velocity.y += definition.physics.upwardForce;

        return velocity;
    }

    ///-------------------------------------------/// 
    /// ランダム初期回転生成
    ///-------------------------------------------///
    Vector3 ParticleFactory::GenerateRandomInitialRotation(
        const ParticleDefinition& definition,
        std::mt19937& randomEngine) {

        std::uniform_real_distribution<float> distX(
            definition.rotation.initialRotationMin.x,
            definition.rotation.initialRotationMax.x);
        std::uniform_real_distribution<float> distY(
            definition.rotation.initialRotationMin.y,
            definition.rotation.initialRotationMax.y);
        std::uniform_real_distribution<float> distZ(
            definition.rotation.initialRotationMin.z,
            definition.rotation.initialRotationMax.z);

        return {
            distX(randomEngine),
            distY(randomEngine),
            distZ(randomEngine)
        };
    }

    ///-------------------------------------------/// 
    /// ランダムスケール生成
    ///-------------------------------------------///
    Vector3 ParticleFactory::GenerateRandomScale(
        const ParticleDefinition& definition,
        std::mt19937& randomEngine) {

        std::uniform_real_distribution<float> distX(
            definition.appearance.startScaleMin.x,
            definition.appearance.startScaleMax.x);
        std::uniform_real_distribution<float> distY(
            definition.appearance.startScaleMin.y,
            definition.appearance.startScaleMax.y);
        std::uniform_real_distribution<float> distZ(
            definition.appearance.startScaleMin.z,
            definition.appearance.startScaleMax.z);

        return {
            distX(randomEngine),
            distY(randomEngine),
            distZ(randomEngine)
        };
    }

    ///-------------------------------------------/// 
    /// ランダム寿命生成
    ///-------------------------------------------///
    float ParticleFactory::GenerateRandomLifetime(
        const ParticleDefinition& definition,
        std::mt19937& randomEngine) {

        std::uniform_real_distribution<float> dist(
            definition.emission.lifetimeMin,
            definition.emission.lifetimeMax);

        return dist(randomEngine);
    }

}
