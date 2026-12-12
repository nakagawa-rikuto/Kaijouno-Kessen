#pragma once
///===Include===///
// エンジン
#include "Engine/Core/ComPtr.h"
#include "Engine/DataInfo/ParticleData.h"
#include "Engine/Graphics/3d/Base/Material3D.h"
// C++ 標準ライブラリ
#include <array>
#include <memory>
#include <vector>

namespace MiiEngine {
	// Particle.CS.hlsl の b0 と同じ定数レイアウト。
	struct ParticleStepConstants {
		enum Flag : uint32_t {
			ColorGradient = 1u << 0,
			ScaleAnimation = 1u << 1,
			Rotation = 1u << 2,
			RandomRotation = 1u << 3,
			Swirl = 1u << 4,
			RotationInfluence = 1u << 5,
			OrderedUpdate = 1u << 6,
		};

		uint32_t count;
		float deltaTime;
		uint32_t flags;
		uint32_t seed;
		Vector3 acceleration;
		float damping;
		Vector3 followOffset;
		float billboardSpeed;
		Quaternion emitterRotation;
		Quaternion rotationDelta;
		float swirlingSpeed;
		float expansionRate;
		float rotationInfluence;
		float gravity;
		Vector3 rotationMin;
		float paddingMin;
		Vector3 rotationMax;
		float paddingMax;
		Vector4 startColor;
		Vector4 endColor;
		Vector3 startScale;
		float paddingStart;
		Vector3 endScale;
		float paddingEnd;
	};
	static_assert(sizeof(ParticleStepConstants) == 48 * sizeof(uint32_t));

	struct ParticleStep {
		static constexpr uint32_t kSpawn = 0x80000000u;
		ParticleStepConstants constants{};
		// 生存粒子は前回のインデックス、新規粒子は kSpawn を立てた新規データのインデックス。
		std::vector<uint32_t> sources;
		std::vector<ParticleData> spawns;
		ParticleUpdateProgram program{};
	};

	class ParticleCommon {
	public:
		/// <summary>
		/// 描画用マテリアルと交互に読み書きする粒子バッファを作る。
		/// </summary>
		void Initialize(ID3D12Device* device, uint32_t capacity);

		/// <summary>
		/// 更新用データを GPU に転送し、粒子の計算を実行して読み取り先を切り替える。
		/// </summary>
		void Simulate(ID3D12GraphicsCommandList* commandList, const ParticleStep& step);

		/// <summary>
		/// 描画に使うマテリアルと最新の粒子バッファを設定する。
		/// </summary>
		void Bind(ID3D12GraphicsCommandList* commandList);

	private: ///===メンバ変数===///
		std::unique_ptr<Material3D> material_;
		std::array<ComPtr<ID3D12Resource>, 2> particleBuffers_;
		size_t readBuffer_ = 0;

		// フレーム内の各 Dispatch は別のアップロード領域を参照する。
		std::vector<ComPtr<ID3D12Resource>> uploads_;
		uint64_t uploadFrame_ = 0;
		size_t nextUpload_ = 0;
		UINT64 spawnOffset_ = 0;
		UINT64 programOffset_ = 0;
	};
}
