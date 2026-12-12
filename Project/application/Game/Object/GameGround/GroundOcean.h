#pragma once
///===Include===///
// Collider
#include "application/Game/Object/GameObject/GameObject.h"
// Ocean
#include "Engine/Graphics/Ocean/FFT/FFTOceanGenerator.h"
// ゲーム
#include "application/Drawing/3d/Object3d.h"

///=====================================================///
/// GroundOcean
///=====================================================///
class GroundOcean : public GameObject<MiiEngine::AABBCollider> {
public:
	/// <summary>
	/// コンストラクタ。
	/// </summary>
	GroundOcean() = default;

	/// <summary>
	/// デストラクタ
	/// </summary>
	~GroundOcean();

	/// <summary>
	/// 初期化処理
	/// </summary>
	void Initialize()override;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update()override;

	/// <summary>
	/// 描画処理
	/// </summary>
	/// <param name="mode">BlendModeの適用</param>
	void Draw(MiiEngine::BlendMode mode = MiiEngine::BlendMode::KBlendModeNormal)override;

	/// <summary>
	/// ImGui情報の表示
	/// </summary>
	void ShowImGui();

	/// <summary>
	/// 波紋を追加します。
	/// </summary>
	/// <param name="pos">波紋の位置。</param>
	/// <param name="radius">波紋の半径。</param>
	/// <param name="strength">波紋の強度。</param>
	void AddRipple(const Vector3& pos, float radius, float strength);

	/// <summary>
	/// XZ から広がる波。波長、振幅、速度、寿命を指定する。
	/// </summary>
	/// <param name="pos"></param>
	/// <param name="wavelength"></param>
	/// <param name="amplitude"></param>
	/// <param name="speed"></param>
	/// <param name="lifetime"></param>
	void EmitWave(const Vector3& pos, float wavelength = 12.0f, float amplitude = 0.85f, float speed = 9.0f, float lifetime = 5.0f);

	/// <summary>
	///  pos は発生時の波の中心。角度、横幅、前後の長さ、振幅、速度、寿命を指定する。
	/// </summary>
	/// <param name="pos"></param>
	/// <param name="settings"></param>
	void EmitDirectionalWave(const Vector3& pos, const MiiEngine::DirectionalOceanWaveSettings& settings = {});

	/// <summary>
	/// 水位と水平流速を返す。海の範囲外では値なし。毎フレームの Update 後に取得する。
	/// </summary>
	/// <param name="worldXZ"></param>
	/// <returns></returns>
	std::optional<MiiEngine::OceanSurfaceSample> SampleSurface(const Vector2& worldXZ) const;

	/// <summary>
	/// 攻撃の着弾位置を水面に投影し、波紋と水しぶきを出す。
	/// </summary>
	/// <param name="pos"></param>
	/// <param name="radius"></param>
	/// <param name="strength"></param>
	void AddImpactSplash(const Vector3& pos, float radius, float strength);

	/// <summary>
	/// 衝突処理
	/// </summary>
	/// <param name="collider">衝突先のCollider</param>
	void OnCollision(MiiEngine::Collider* collider)override;

public: ///===Setter===///
	/// <summary>
	///
	/// </summary>
	/// <param name="enabled"></param>
	void SetGerstnerEnabled(bool enabled) { fftOcean_->SetGerstnerEnabled(enabled); }
	// 位置
	void SetTranslate(const Vector3& translate) override;

private: ///===メンバ変数===///

	/// ===オーシャン=== ///
	std::unique_ptr<MiiEngine::FFTOceanGenerator> fftOcean_;
	Object3d seabed_;
};

