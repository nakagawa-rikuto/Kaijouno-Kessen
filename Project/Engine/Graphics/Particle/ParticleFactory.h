#pragma once
///===Include===///
// 関連ヘッダー
#include "ParticleDefinition.h"
// エンジン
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
        /// 定義と乱数を使って粒子の初期位置・速度・外見・寿命を決める。
        /// </summary>
        /// <param name="definition">パーティクルの定義データ</param>
        /// <param name="randomEngine">乱数生成器</param>
        /// <param name="position">発生位置</param>
        /// <returns>生成されたパーティクルデータ</returns>
        static ParticleData CreateParticle(
            const ParticleDefinition& definition,
            std::mt19937& randomEngine,
            const Vector3& position);

    private: ///===メンバ関数===///
        /// <summary>
        /// 設定範囲または発生点からの放射方向で初速を決め、上向きの力を加える。
        /// </summary>
        static Vector3 GenerateRandomVelocity(
            const ParticleDefinition& definition,
            std::mt19937& randomEngine,
            const Vector3& position);

        /// <summary>
        /// 各軸の設定範囲から粒子の初期回転を抽選する。
        /// </summary>
        static Vector3 GenerateRandomInitialRotation(
            const ParticleDefinition& definition,
            std::mt19937& randomEngine);

        /// <summary>
        /// 各軸の設定範囲から粒子の初期スケールを抽選する。
        /// </summary>
        static Vector3 GenerateRandomScale(
            const ParticleDefinition& definition,
            std::mt19937& randomEngine);

        /// <summary>
        /// 設定された範囲から粒子の寿命を抽選する。
        /// </summary>
        static float GenerateRandomLifetime(
            const ParticleDefinition& definition,
            std::mt19937& randomEngine);
    };
}
