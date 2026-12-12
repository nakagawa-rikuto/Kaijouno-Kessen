#pragma once
///===Include===///
/// ===include=== ///
// Engine
#include "Engine/Graphics/2d/Sprite/SpriteCommon.h"

///=====================================================///
/// Object2d
///=====================================================///
class Object2d : public MiiEngine::SpriteCommon {
public:
	/// <summary>
	/// コンストラクタ。
	/// </summary>
	Object2d() = default;

	/// <summary>
	/// コンストラクタ、デストラクタ
	/// </summary>
	~Object2d();

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="textureFilePath">初期化に使用するテクスチャファイルのパスを表す文字列。</param>
	void Initialize(const std::string textureFilePath, MiiEngine::GroundType type = MiiEngine::GroundType::Front) override;

public: ///===Setter===///
	// 座標
	void SetPosition(const Vector2& position);
	// 回転
	void SetRotation(const float& rotation);
	// サイズ
	void SetSize(const Vector2& size);
	// 色
	void SetColor(const Vector4& color);
	// アンカーポイント
	void SetAnchorPoint(const Vector2& anchorPoint);
	// フリップ
	void SetFlipX(const bool& flip);
	// 画像を上下に反転するか設定する。
	void SetFlipY(const bool& flip);
	// テクスチャ左上座標
	void SetTextureLeftTop(const Vector2& textureLeftTop);
	// テクスチャ切り出しサイズ
	void SetTextureSize(const Vector2& textureSize);

public: ///===Getter===///
	// 座標
	const Vector2& GetPosition() const;
	// 回転
	const float& GetRotation() const;
	// サイズ
	const Vector2& GetSize() const;
	// 色
	const Vector4& GetColor() const;
};

