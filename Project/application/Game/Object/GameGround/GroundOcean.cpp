///===Include===///
// 対応するヘッダー
#include "GroundOcean.h"
// Service
#include "Service/Camera.h"
#include "Service/Particle.h"

namespace {
	constexpr char kSeabedModelName[] = "RockSebed";
	constexpr float kSeabedDepth = 6.0f;
	constexpr float kOceanSize = 1000.0f;
	constexpr float kOceanHalfSize = kOceanSize * 0.5f;
	const MiiEngine::AABB kOceanBounds{
		{-kOceanHalfSize, -2.0f, -kOceanHalfSize}, {kOceanHalfSize, 0.0f, kOceanHalfSize}
	};
}

///-------------------------------------------///
///	位置の設定
///-------------------------------------------///
void GroundOcean::SetTranslate(const Vector3& translate) {
	MiiEngine::Collider::SetTranslate(translate);
	SetAABB(kOceanBounds);
	fftOcean_->SetTranslate(translate);
	seabed_.SetTranslate({translate.x, translate.y - kSeabedDepth, translate.z});
}

///-------------------------------------------///
/// デストラクタ
///-------------------------------------------///
GroundOcean::~GroundOcean() {
	fftOcean_.reset();
}

///-------------------------------------------///
/// 初期化
///-------------------------------------------///
void GroundOcean::Initialize() {

	// AABBコライダーの初期化と設定
	GameObject::Initialize();
	SetAABB(kOceanBounds);

	// 水底の仮モデル。岩場モデルに差し替えたら位置と大きさを調整する。
	seabed_.Init(std::make_unique<MiiEngine::Model>(), kSeabedModelName);
	seabed_.SetTranslate({ 0.0f, -kSeabedDepth, 0.0f });
	seabed_.SetScale({ 1.0f, 1.0f, 1.0f });
	seabed_.Update();

	// FFTオーシャンの初期化
	fftOcean_ = std::make_unique<MiiEngine::FFTOceanGenerator>();
	fftOcean_->Initialize(512);
	fftOcean_->SetTranslate({ 0.0f, 0.0f, 0.0f });
	fftOcean_->SetSize(kOceanSize);

	// アクティブカメラを設定
	fftOcean_->SetCamera(Service::Camera::GetActiveCamera());
	
	// プリセットの読み込み
	fftOcean_->LoadPresetIfExists("FFTOcean_3");
	fftOcean_->SetGerstnerEnabled(false);

	// 初回更新
	fftOcean_->Update();
}

///-------------------------------------------///
/// 更新
///-------------------------------------------///
void GroundOcean::Update() {
	seabed_.Update();

	// オーシャンの更新
	fftOcean_->Update();
}

///-------------------------------------------///
/// 描画
///-------------------------------------------///
void GroundOcean::Draw(MiiEngine::BlendMode mode) {
	// 色と深度をキャプチャする前に水底を描く。
	seabed_.Draw(MiiEngine::BlendMode::kBlendModeNone);
	fftOcean_->SetCamera(Service::Camera::GetActiveCamera());
	fftOcean_->Draw(mode);
}

///-------------------------------------------///
/// ImGui情報の表示
///-------------------------------------------///
void GroundOcean::ShowImGui() {
#ifdef USE_IMGUI
	// オーシャンのImGui表示
	fftOcean_->ShowImGui();
#endif // USE_IMGUI
}

///-------------------------------------------///
/// 波紋の追加
///-------------------------------------------///
void GroundOcean::AddRipple(const Vector3& pos, float radius, float strength) {
	// 波紋の追加
	fftOcean_->AddRipple(pos, radius, strength);
}

///-------------------------------------------///
/// 波の発生
///-------------------------------------------///
void GroundOcean::EmitWave(const Vector3& pos, float wavelength, float amplitude, float speed, float lifetime) {
	fftOcean_->EmitWave(pos, wavelength, amplitude, speed, lifetime);
}

///-------------------------------------------///
/// 方向性のある波の発生
///-------------------------------------------///
void GroundOcean::EmitDirectionalWave(const Vector3& pos, const MiiEngine::DirectionalOceanWaveSettings& settings) {
	fftOcean_->EmitDirectionalWave(pos, settings);
}

///-------------------------------------------///
/// 水面のサンプルを取得する。
///-------------------------------------------///
std::optional<MiiEngine::OceanSurfaceSample> GroundOcean::SampleSurface(const Vector2& worldXZ) const {
	return fftOcean_->SampleSurface(worldXZ);
}

///-------------------------------------------///
/// 衝突時のスプラッシュを追加
///-------------------------------------------///
void GroundOcean::AddImpactSplash(const Vector3& pos, float radius, float strength) {
	Vector3 surfacePosition{ pos.x, GetAABB().max.y, pos.z };
	AddRipple(surfacePosition, radius, strength);
	surfacePosition.y += 0.1f;
	Service::Particle::Emit("EnemyGroundSplash", surfacePosition);
}

///-------------------------------------------///
/// 衝突判定
///-------------------------------------------///
void GroundOcean::OnCollision(MiiEngine::Collider* collider) {
	collider;
}
