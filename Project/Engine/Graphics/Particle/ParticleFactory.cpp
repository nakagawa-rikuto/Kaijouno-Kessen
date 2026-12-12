///===Include===///
// 対応するヘッダー
#include "ParticleFactory.h"
// Math
#include "Math/sMath.h"
// c++
#include <algorithm>

namespace MiiEngine {
    namespace {
        ///-------------------------------------------///
        /// 2 つの値を下限と上限に並べて一様乱数分布を作る
        ///-------------------------------------------///
        std::uniform_real_distribution<float> Range(float a, float b) {
            return std::uniform_real_distribution<float>((std::min)(a, b), (std::max)(a, b));
        }
    }

    ///-------------------------------------------///
    /// 定義と乱数を使って粒子の初期位置・速度・外見・寿命を決める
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
    /// 設定範囲または発生点からの放射方向で初速を決め、上向きの力を加える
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
    /// 各軸の設定範囲から粒子の初期回転を抽選する
    ///-------------------------------------------///
    Vector3 ParticleFactory::GenerateRandomInitialRotation(
        const ParticleDefinition& definition,
        std::mt19937& randomEngine) {
        // 各軸の初期回転を設定範囲から個別に抽選する。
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
    /// 各軸の設定範囲から粒子の初期スケールを抽選する
    ///-------------------------------------------///
    Vector3 ParticleFactory::GenerateRandomScale(
        const ParticleDefinition& definition,
        std::mt19937& randomEngine) {
        // 各軸の初期スケールを設定範囲から個別に抽選する。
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
    /// 設定された範囲から粒子の寿命を抽選する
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
