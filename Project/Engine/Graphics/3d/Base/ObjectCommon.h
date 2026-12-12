#pragma once
///===Include===///
/// ===include=== ///
#include "Engine/Graphics/3d/Base/Material3D.h"
#include "Engine/Graphics/3d/Base/Transform3D.h"
#include "Engine/Graphics/Base/BufferBase.h"
// Data
#include "Engine/DataInfo/LightData.h"
// c++
#include <memory>

namespace MiiEngine {
	///=====================================================///
	/// オブジェクト共通部
	///=====================================================///
	class ObjectCommon {
	public:
		/// <summary>
		/// コンストラクタ・デストラクタ
		/// </summary>
		ObjectCommon();

		/// <summary>
		/// デストラクタ。
		/// </summary>
		~ObjectCommon();

		// 初期化
		void Initialize(ID3D12Device* device, LightType type); // オブジェクトを読み込まない場合の初期化

		// 描画
		void Bind(ID3D12GraphicsCommandList* commandList);

	public: ///===Setter===///
		// Material
		void SetMaterialData(const Vector4& color, const float& shininess, const Matrix4x4& uvTransform);
		// ワールドトランスフォーム
		void SetTransformData(const Matrix4x4& WVP, const Matrix4x4& World, const Matrix4x4& WorldInverseTranspose);
		// Light
		void SetLightType(LightType type);
		// DirectionalLight
		void SetDirectionLight(const Vector4& color, const Vector3& direction, const float& intensity);
		// PointLight
		void SetPointLightData(const Vector4& color, const Vector3& position, const float& intensity, const float& radius, const float& decay);
		// SpotLight
		void SetSpotLightData(const Vector4& color, const Vector3& position, const Vector3& direction, const float& intensity, const float& distance, const float& decay, const float& cosAngle);
		// CameraForGPU
		void SetCameraForGPU(const Vector3& translate);
		// EnvironmentMap
		void SetEnvironmentMapData(bool enable, float strength);

	public: ///===Getter===///
		// Getter
		LightType GetLightType() const;

	private: ///===メンバ変数===///

		// バッファリソース
		std::unique_ptr<Material3D> material_;
		std::unique_ptr<Transform3D> wvp_;
		std::unique_ptr<BufferBase> directionalLight_;
		std::unique_ptr<BufferBase> camera3D_;
		std::unique_ptr<BufferBase> pointLight_;
		std::unique_ptr<BufferBase> spotLight_;
		std::unique_ptr<BufferBase> environmentMap_;

		// バッファリソース内のデータを指すポインタ
		MaterialData3D* materialData_ = nullptr;
		TransformationMatrix3D* wvpMatrixData_ = nullptr;
		DirectionalLight* directionalLightData_ = nullptr;
		CameraForGPU* cameraForGPUData_ = nullptr;
		PointLight* pointLightData_ = nullptr;
		SpotLight* spotLightData_ = nullptr;
		EnviromentMap* environmentMapData_ = nullptr;
	};
}

