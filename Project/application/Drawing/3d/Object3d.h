#pragma once
///===Include===///
// エンジン
#include "Engine/Graphics/3d/Model/Model.h"
#include "Engine/Graphics/3d/Model/AnimationModel.h"

///=====================================================///
/// Object3D
///=====================================================///
class Object3d {
public:
	/// <summary>
	/// コンストラクタ。
	/// </summary>
	Object3d() = default;

	/// <summary>
	/// デストラクタ
	/// </summary>
	~Object3d();

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="type">初期化するオブジェクトの種類を指定します。</param>
	/// <param name="modelName">使用するモデルの名前（識別またはロードに使われる文字列）。</param>
	/// <param name="light">照明の種類を指定します。省略時は LightType::None（照明なし）が使用されます。</param>
	void Init(std::unique_ptr<MiiEngine::ModelCommon> model, const std::string& modelName, MiiEngine::LightType light = MiiEngine::LightType::None);

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();

	/// <summary>
	/// 描画処理
	/// </summary>
	/// <param name="mode">描画に使用するブレンドモード。省略した場合は BlendMode::KBlendModeNormal が使用される。</param>
	void Draw(MiiEngine::BlendMode mode = MiiEngine::BlendMode::KBlendModeNormal);

	/// <summary>
	/// 親オブジェクトへの参照をクリア
	/// </summary>
	void ClearParent();

public: ///===Setter===///
	// ModelCommon 型の親オブジェクトを設定
	void SetParent(MiiEngine::ModelCommon* parent);
	// 親からのオフセットを設定
	void SetParentOffset(const Vector3& offset);
	// モデルTransform
	void SetTranslate(const Vector3& translate);
	// Rotate
	void SetRotate(const Quaternion& rotate);
	// Scale
	void SetScale(const Vector3& scale);
	// モデルColor
	void SetColor(const Vector4& color);
	// Light
	void SetLight(MiiEngine::LightType type);
	// LightData
	void SetLightData(MiiEngine::LightInfo light);
	// 環境マップ
	void SetEnvironmentMapData(bool flag, float string);

public: ///===Getter===///
	// 親からのオフセットを取得
	const Vector3& GetParentOffset() const;
	// Transform（位置、回転、拡縮）を取得
	const Vector3& GetWorldTranslate() const;
	// Rotate
	const Quaternion& GetWorldRotate() const;
	// Scale
	const Vector3& GetWorldScale() const;
	// Transform
	const MiiEngine::QuaternionTransform& GetWorldTransform() const;
	// Color（色）を取得
	const Vector4& GetColor() const;
	// ModelCommonオブジェクトへのポインターを取得
	MiiEngine::ModelCommon* GetModelCommon();

private: ///===メンバ変数===///

	/// ===クラス=== ///
	std::unique_ptr<MiiEngine::ModelCommon> model_;
};

