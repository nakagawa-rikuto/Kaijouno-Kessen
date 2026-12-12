///===Include===///
// 対応するヘッダー
#include "SelectScene.h"
// SceneManager
#include "Engine/System/Managers/SceneManager.h"
// Service
#include "Service/PostEffect.h"
#include "Service/DeltaTime.h"
// 数学
#include "Math/TransformationMath.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <iterator>

namespace {
	const Vector3 kBoxSize{3.5f, 0.7f, 2.5f};
	constexpr Vector4 kBoxColors[] = {
		{0.87f, 0.38f, 0.08f, 1.0f},
		{0.83f, 0.67f, 0.12f, 1.0f},
		{0.71f, 0.19f, 0.14f, 1.0f},
		{0.41f, 0.67f, 0.22f, 1.0f}
	};
}

///-------------------------------------------///
/// デストラクタ
///-------------------------------------------///
SelectScene::~SelectScene() {
	oceanGround_.reset();
}

///-------------------------------------------///
/// 初期化
///-------------------------------------------///
void SelectScene::Initialize() {
	// ISceneの初期化(デフォルトカメラとカメラマネージャ)
	IScene::Initialize();

	// ポストエフェクトをクリア
	Service::PostEffect::ClearEffects();
	Service::PostEffect::AddEffect(MiiEngine::OffScreenType::CopyImage);

	// Oceanを生成
	oceanGround_ = std::make_unique<GroundOcean>();
	oceanGround_->Initialize();
	AddFloatingBox();

	// 水面越しに仮モデルが見える位置から始める。
	defaultCamera_->SetTranslate({ 0.0f, 10.0f, -24.0f });
	defaultCamera_->SetRotate(Math::EulerToQuaternion({ 15.0f, 0.0f, 0.0f }));
	defaultCamera_->SetForY(kCameraFieldOfView);
	defaultCamera_->Update();
	oceanGround_->Update();
}

///-------------------------------------------///
/// 更新
///-------------------------------------------///
void SelectScene::Update() {
	/// ===デバック用ImGui=== ///
#ifdef USE_IMGUI
	ImGui::Begin("SelectScene");

	if (ImGui::Button("水上から見る")) {
		defaultCamera_->SetNearClip(kPreviewNearClip);
		defaultCamera_->SetTranslate({0.0f, 8.0f, -24.0f});
		defaultCamera_->SetRotate(Math::EulerToQuaternion({18.0f, 0.0f, 0.0f}));
		defaultCamera_->Update();
	}
	ImGui::SameLine();
	if (ImGui::Button("水中から見上げる")) {
		defaultCamera_->SetNearClip(kPreviewNearClip);
		defaultCamera_->SetTranslate({0.0f, -2.0f, -12.0f});
		defaultCamera_->SetRotate(Math::EulerToQuaternion({-57.0f, 0.0f, 0.0f}));
		defaultCamera_->Update();
	}
	ImGui::SameLine();
	if (ImGui::Button("水面の境目を見る")) {
		// ニア面を波面と交差させ、水上と水中を一画面に入れる。
		defaultCamera_->SetNearClip(kSurfacePreviewNearClip);
		defaultCamera_->SetTranslate({0.0f, 0.0f, -12.0f});
		defaultCamera_->SetRotate(Math::EulerToQuaternion({1.0f, 0.0f, 0.0f}));
		defaultCamera_->Update();
	}

	defaultCamera_->ImGuiUpdate();
	defaultCamera_->DebugUpdate();
	if (ImGui::SliderFloat("箱の相対密度", &boxDensity_, 0.1f, 1.25f, "%.2f")) {
		for (auto& box : floatingBoxes_) {
			box.buoyancy.SetShape(kBoxSize * 0.5f, boxDensity_);
		}
	}
	if (ImGui::Button("箱を追加")) {
		AddFloatingBox();
	}
	ImGui::SameLine();
	if (ImGui::Button("すべて落とし直す")) {
		for (std::size_t i = 0; i < floatingBoxes_.size(); ++i) {
			ResetFloatingBox(floatingBoxes_[i], i);
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("箱の横から直進波を出す")) {
		EmitWaveAcrossBoxes();
	}
	ImGui::Text("箱の数 %zu", floatingBoxes_.size());
	if (ImGui::TreeNodeEx("箱の位置", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::BeginChild("BoxPositions", {0.0f, ImGui::GetTextLineHeightWithSpacing() * 4.0f});
		ImGuiListClipper clipper;
		clipper.Begin(static_cast<int>(floatingBoxes_.size()));
		while (clipper.Step()) {
			for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
				const auto& position = floatingBoxes_[static_cast<std::size_t>(i)].transform.translate;
				ImGui::Text("箱 %d   X %.2f / Z %.2f", i + 1, position.x, position.z);
			}
		}
		ImGui::EndChild();
		ImGui::TreePop();
	}

	oceanGround_->Information();
	oceanGround_->ShowImGui();
	ImGui::End();
#endif // USE_IMGUI

	oceanGround_->Update();
	const float deltaTime = Service::DeltaTime::GetDeltaTime();
	for (auto& box : floatingBoxes_) {
		box.buoyancy.Update(box.transform, *oceanGround_, deltaTime);
		box.model.SetTranslate(box.transform.translate);
		box.model.SetRotate(box.transform.rotate);
		box.model.Update();
	}
}

///-------------------------------------------///
/// 選択シーンに浮遊する箱を追加する。
///-------------------------------------------///
void SelectScene::AddFloatingBox() {
	const std::size_t index = floatingBoxes_.size();
	auto& box = floatingBoxes_.emplace_back();
	box.model.Init(std::make_unique<MiiEngine::Model>(), "cube", MiiEngine::LightType::Lambert);
	box.model.SetColor(kBoxColors[index % std::size(kBoxColors)]);
	box.model.SetScale(kBoxSize);
	ResetFloatingBox(box, index);
}

///-------------------------------------------///
/// 列の配置に合わせて箱の位置と浮力の状態を初期化する。
///-------------------------------------------///
void SelectScene::ResetFloatingBox(FloatingBox& box, std::size_t index) {
	// 波の横幅に沿う列に並べ、5 個ごとに次の列へ進む。
	constexpr float offsetsZ[]{0.0f, 5.0f, -5.0f, 10.0f, -10.0f};
	const float x = static_cast<float>(index / std::size(offsetsZ)) * 5.0f;
	const float z = -5.0f + offsetsZ[index % std::size(offsetsZ)];
	box.transform = {kBoxSize, Math::EulerToQuaternion({12.0f, 18.0f, -9.0f}), {x, 3.0f, z}};
	box.buoyancy.SetShape(kBoxSize * 0.5f, boxDensity_);
	box.buoyancy.ResetVelocity();
	box.model.SetTranslate(box.transform.translate);
	box.model.SetRotate(box.transform.rotate);
	box.model.Update();
}

///-------------------------------------------///
/// 箱の配置範囲に合わせて海面に波を発生させる。
///-------------------------------------------///
void SelectScene::EmitWaveAcrossBoxes() {
	// 浮遊する箱を囲む XZ 平面上の範囲を求める。
	const auto& first = floatingBoxes_.front().transform.translate;
	float minX = first.x;
	float maxX = first.x;
	float minZ = first.z;
	float maxZ = first.z;
	for (const auto& box : floatingBoxes_) {
		const auto& position = box.transform.translate;
		minX = (std::min)(minX, position.x);
		maxX = (std::max)(maxX, position.x);
		minZ = (std::min)(minZ, position.z);
		maxZ = (std::max)(maxZ, position.z);
	}

	// 波が箱の手前から全体を通過するように幅と寿命を決める。
	constexpr float approach = 10.0f;
	MiiEngine::DirectionalOceanWaveSettings wave;
	wave.width = (std::max)(wave.width, (maxZ - minZ + kBoxSize.z) / 0.65f);
	wave.lifetime = (std::max)(wave.lifetime, (maxX - minX + approach + wave.length * 0.5f) / wave.speed + 1.0f);
	oceanGround_->EmitDirectionalWave({minX - approach, 0.0f, (minZ + maxZ) * 0.5f}, wave);
}

///-------------------------------------------///
/// 描画
///-------------------------------------------///
void SelectScene::Draw() {
	for (auto& box : floatingBoxes_) {
		box.model.Draw(MiiEngine::BlendMode::kBlendModeNone);
	}
	oceanGround_->Draw();
}
