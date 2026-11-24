#include "GroundOcean.h"
// Service
#include "Service/Input.h"
#include "Service/Camera.h"

namespace {
	constexpr char kSeabedModelName[] = "RockSebed";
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
	GameObject::SetAABB({ { -500.0f, -2.0f, -500.0f }, { 500.0f, 0.0f, 500.0f } });

	// 水底の仮モデル。岩場モデルに差し替えたら位置と大きさを調整する。
	seabed_.Init(std::make_unique<MiiEngine::Model>(), kSeabedModelName);
	seabed_.SetTranslate({ 0.0f, -2.5f, 0.0f });
	seabed_.SetScale({ 12.0f, 1.0f, 12.0f });
	seabed_.Update();

	// FFTオーシャンの初期化
	fftOcean_ = std::make_unique<MiiEngine::FFTOceanGenerator>();
	fftOcean_->Initialize(512);
	fftOcean_->SetTranslate({ 0.0f, 0.0f, 0.0f });
	fftOcean_->SetSize(1000.0f);

	// アクティブカメラを設定
	fftOcean_->SetCamera(Service::Camera::GetActiveCamera());

	// OceanParamsの初期設定
	MiiEngine::OceanParams oceanParams = fftOcean_->GetOceanParams();
	oceanParams.gridWidth = 1000.0f;
	oceanParams.windDirection = { 1.0f, 1.0f };
	oceanParams.windowSpeed = 9.5f;
	oceanParams.amplitude = 36.0f;
	oceanParams.lambda = 0.15f;
	fftOcean_->SetOceanParams(oceanParams);
	
	// Oceanの描画コールバックを設定
	MiiEngine::OceanRenderCB oceanRenderCB = fftOcean_->GetOceanRenderCB();
	oceanRenderCB.sunDirection = { 0.0f, 0.7f, 0.9f };
	oceanRenderCB.sunPower = 1.3f;
	oceanRenderCB.fresnelBias = 0.02f;
	oceanRenderCB.roughness = 0.36f;
	oceanRenderCB.deepColor = { 0.018f, 0.075f, 0.11f };
	oceanRenderCB.shallowColor = { 0.18f, 0.44f, 0.43f };
	oceanRenderCB.sssStrength = 0.01f;
	oceanRenderCB.foamSoftness = 1.0f;
	oceanRenderCB.OceanOpacity = 1.0f;
	oceanRenderCB.useShallowWater = 1.0f;
	oceanRenderCB.longWaveAmplitude = 0.24f;
	oceanRenderCB.longWaveCycles = 38.0f;
	oceanRenderCB.longWaveSpeed = 1.2f;
	oceanRenderCB.detailNormalStrength = 0.055f;
	oceanRenderCB.causticsStrength = 0.24f;
	fftOcean_->SetOceanRenderCB(oceanRenderCB);

	// 初回更新
	fftOcean_->Update();
}

///-------------------------------------------/// 
/// 更新
///-------------------------------------------///
void GroundOcean::Update() {
	seabed_.Update();

	// アクティブカメラを毎フレーム同期
	fftOcean_->SetCamera(Service::Camera::GetActiveCamera());
	// オーシャンの更新
	fftOcean_->Update();
}

///-------------------------------------------/// 
/// 描画
///-------------------------------------------///
void GroundOcean::Draw(MiiEngine::BlendMode mode) {
	// 色と深度をキャプチャする前に水底を描く。
	seabed_.Draw(MiiEngine::BlendMode::kBlendModeNone);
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
/// 衝突判定
///-------------------------------------------///
void GroundOcean::OnCollision(MiiEngine::Collider* collider) {
	collider;
}
