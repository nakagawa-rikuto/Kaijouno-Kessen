#pragma once
///===Include===///
/// ===include=== ///
// Buffer
#include "Engine/Graphics/3d/Base/VertexBuffer3D.h"
#include "Engine/Graphics/3d/Base/IndexBuffer3D.h"
#include "Engine/Graphics/3d/Base/ObjectCommon.h"
// Data
#include "Engine/DataInfo/BlendModeData.h"
// c++
#include <memory>
#include <string>

namespace MiiEngine {
	/// ===前方宣言=== ///
	class CameraCommon;

	///=====================================================///
	/// モデル共通部
	///=====================================================///
	class ModelCommon {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		ModelCommon() = default;

		/// <summary>
		/// コンストラクタ・デストラクタ
		/// </summary>
		virtual ~ModelCommon();

		/// <summary>
		/// 初期化処理、順数仮想関数
		/// </summary>
		/// <param name="modelName">初期化に使用するモデル名。</param>
		/// <param name="type">ライトの種類を表す値（LightType）。</param>
		virtual void Initialize(const std::string& modelName, LightType type);

		/// <summary>
		/// 更新処理
		/// </summary>
		virtual void Update();

		/// <summary>
		/// 描画処理、純粋仮想関数
		/// </summary>
		/// <param name="mode">描画に使用するブレンドモード。BlendMode 列挙型で合成方法を指定します。</param>
		virtual void Draw(BlendMode mode);

		/// <summary>
		/// 生成処理
		/// </summary>
		/// <param name="device">リソースの作成に使用するID3D12Deviceへのポインター。nullであってはなりません。</param>
		/// <param name="type">作成するライトの種類を示すLightTypeの値。</param>
		void Create(ID3D12Device* device, LightType type);

		/// <summary>
		/// 描画処理
		/// </summary>
		/// <param name="commandList">バインドおよび操作に使用する ID3D12GraphicsCommandList へのポインター。</param>
		void Bind(ID3D12GraphicsCommandList* commandList);

		/// <summary>
		///  親の解除
		/// </summary>
		void ClearParent();

		// ジョイントの親を解除
		void ClearJointParent();

	public: ///===Setter===///
		// 親オブジェクトを設定
		void SetParent(ModelCommon* parent);
		// Offset
		void SetParentOffset(const Vector3& offset);
		// ジョイントの親を設定
		void SetJointParent(ModelCommon* parent, const std::string& jointName);
		// Translate
		void SetTranslate(const Vector3& position);
		// Rotate
		void SetRotate(const Quaternion& rotate);
		// Scale
		void SetScale(const Vector3& scale);
		// Color
		void SetColor(const Vector4& color);
		// Light
		void SetLightType(LightType type);
		// LightData
		void SetLightData(LightInfo light);
		// 環境マップ
		void SetEnvironmentMapData(bool flag, float string);

	public: ///===Getter===///
		// 親オブジェクトに対するオフセットを返す。
		const Vector3& GetParentOffset() const;
		// ジョイントを取得
		virtual Matrix4x4 GetJointWorldMatrix(const std::string& jointName) const;
		// Transformを取得
		const Vector3& GetWorldTranslate() const;
		// Rotate
		const Quaternion& GetWorldRotate() const;
		// Scale
		const Vector3& GetWorldScale() const;
		// Transform（位置、回転、拡縮）を取得
		const QuaternionTransform& GetWorldTransform() const;
		// Color（色）を取得
		const Vector4& GetColor() const;
		// WorldMatrixを取得
		const Matrix4x4& GetWorldMatrix() const;


	protected: ///===メンバ変数===///

		/// ===バッファビュー=== ///
		D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
		D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

		/// ===バッファリソース内のデータを指すポインタ=== ///
		VertexData3D* vertexData_ = nullptr;
		uint32_t* indexData_ = nullptr;

		/// ===モデル情報=== ///
		ModelData modelData_;
		EulerTransform uvTransform_;
		QuaternionTransform worldTransform_;
		Vector4 color_;

		/// ===親子関係=== ///
		ModelCommon* parent_ = nullptr;
		Vector3 parentOffset_ = { 0.0f,0.0f,0.0f };

		/// ===Light=== ///
		LightInfo light_;

		/// ===Camera=== ///
		MiiEngine::CameraCommon* camera_ = nullptr;

		/// ===環境マップ=== ///
		EnvironmentMapInfo environmentMapInfo_;

		/// ===Joint=== ///
		ModelCommon* jointParentModel_ = nullptr;
		std::string jointParentName_;

	private: ///===メンバ変数===///

		// バッファリソース
		std::unique_ptr<VertexBuffer3D> vertex_;
		std::unique_ptr<IndexBuffer3D> index_;
		std::unique_ptr<ObjectCommon> common_;

		// ワールド行列
		Matrix4x4 worldMatrix_;

		// Getter用
		mutable QuaternionTransform cachedWorldTransform_;
		struct WorldTransformCacheDirtyTag {
			mutable bool translate = true;
			mutable bool rotate = true;
			mutable bool scale = true;
		};
		WorldTransformCacheDirtyTag worldTransformCacheDirtyTag_;

	private: ///===メンバ関数===///

		/// <summary>
		/// ワールド行列の再構築
		/// </summary>
		void RebuildWorldMatrix();

		/// <summary>
		/// MaterialDataの書き込み処理
		/// </summary>
		void MaterialDataWrite();

		/// <summary>
		/// Transform情報の書き込み処理
		/// </summary>
		void TransformDataWrite();

		/// <summary>
		/// LightData書き込み処理
		/// </summary>
		void LightDataWrite();

		/// <summary>
		/// CameraData書き込み処理
		/// </summary>
		void CameraDataWrite();

		/// <summary>
		/// EnvironmentMapData書き込み処理
		/// </summary>
		void EnvironmentMapDataWrite();
	};
}

