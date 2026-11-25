#pragma once
/// ===Include=== ///
#include "ParticleDefinition.h"
#include "Engine/DataInfo/ParticleData.h"
// c++
#include <random>

namespace MiiEngine {
    ///=====================================================/// 
    /// パーティクルファクトリー
    /// ParticleDefinitionから動的にパーティクルを生成
    ///=====================================================///
    class ParticleFactory {
    public:

        /// <summary>
        /// 単一のパーティクルデータを生成
        /// </summary>
        /// <param name="definition">パーティクルの定義データ</param>
        /// <param name="randomEngine">乱数生成器</param>
        /// <param name="position">発生位置</param>
        /// <returns>生成されたパーティクルデータ</returns>
        static ParticleData CreateParticle(
            const ParticleDefinition& definition,
            std::mt19937& randomEngine,
            const Vector3& position);

    private:

        /// <summary>
        /// ランダムな速度を生成
        /// </summary>
        static Vector3 GenerateRandomVelocity(
            const ParticleDefinition& definition,
            std::mt19937& randomEngine,
            const Vector3& position);

        /// <summary>
        /// ランダムな初期回転を生成
        /// </summary>
        static Vector3 GenerateRandomInitialRotation(
            const ParticleDefinition& definition,
            std::mt19937& randomEngine);

        /// <summary>
        /// ランダムなスケールを生成
        /// </summary>
        static Vector3 GenerateRandomScale(
            const ParticleDefinition& definition,
            std::mt19937& randomEngine);

        /// <summary>
        /// ランダムな寿命を生成
        /// </summary>
        static float GenerateRandomLifetime(
            const ParticleDefinition& definition,
            std::mt19937& randomEngine);

    };
}
