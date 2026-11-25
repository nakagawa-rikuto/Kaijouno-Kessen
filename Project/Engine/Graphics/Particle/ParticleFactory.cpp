#include "ParticleFactory.h"
// Math
#include "Math/sMath.h"
// c++
#include <algorithm>

namespace MiiEngine {
    namespace {
        std::uniform_real_distribution<float> Range(float a, float b) {
            return std::uniform_real_distribution<float>((std::min)(a, b), (std::max)(a, b));
        }
    }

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

            auto distX = Range(-definition.physics.explosionRange.x, definition.physics.explosionRange.x);
            auto distY = Range(-definition.physics.explosionRange.y, definition.physics.explosionRange.y);
            auto distZ = Range(-definition.physics.explosionRange.z, definition.physics.explosionRange.z);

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
            auto distX = Range(
                definition.physics.velocityMin.x,
                definition.physics.velocityMax.x);
            auto distY = Range(
                definition.physics.velocityMin.y,
                definition.physics.velocityMax.y);
            auto distZ = Range(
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

        auto distX = Range(
            definition.rotation.initialRotationMin.x,
            definition.rotation.initialRotationMax.x);
        auto distY = Range(
            definition.rotation.initialRotationMin.y,
            definition.rotation.initialRotationMax.y);
        auto distZ = Range(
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

        auto distX = Range(
            definition.appearance.startScaleMin.x,
            definition.appearance.startScaleMax.x);
        auto distY = Range(
            definition.appearance.startScaleMin.y,
            definition.appearance.startScaleMax.y);
        auto distZ = Range(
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

        auto dist = Range(
            definition.emission.lifetimeMin,
            definition.emission.lifetimeMax);

        return dist(randomEngine);
    }

}
