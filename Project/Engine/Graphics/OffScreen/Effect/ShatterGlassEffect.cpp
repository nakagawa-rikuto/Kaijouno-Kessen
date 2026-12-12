///===Include===///
// 対応するヘッダー
#include "ShatterGlassEffect.h"
// Service
#include "Service/Render.h"
// C++ 標準ライブラリ
#include <cstdlib>
// ImGui
#ifdef USE_IMGUI
// 外部ライブラリ・Windows SDK
#include <imgui.h>
#endif

namespace MiiEngine {
	///-------------------------------------------///
	/// Setter
	///-------------------------------------------///
	void ShatterGlassEffect::SetData(ShatterGlassData data) {
		data_->progress = data.progress;
		data_->impactX = data.impactX;
		data_->impactY = data.impactY;
		data_->crackDensity = data.crackDensity;
		data_->dispersion = data.dispersion;
		data_->rotation = data.rotation;
		data_->fadeOut = data.fadeOut;
	}

	///-------------------------------------------///
	/// テクスチャの設定
	///-------------------------------------------///
	void ShatterGlassEffect::SetGlassTexture(const std::string& textureName) { textureKeyName_ = textureName; }

	///-------------------------------------------///
	/// 初期化　
	///-------------------------------------------///
	void ShatterGlassEffect::Initialize(ID3D12Device* device, std::shared_ptr<RenderTexture> RenderTexture) {
		// RenderTextureを取得
		outputTexture_ = RenderTexture;

		// テクスチャ名を設定
		textureKeyName_ = "White";

		// Bufferの作成
		buffer_ = std::make_unique<BufferBase>();
		buffer_->Create(device, sizeof(ShatterGlassData));
		buffer_->GetBuffer()->Map(0, nullptr, reinterpret_cast<void**>(&data_));

		// デフォルトパラメータの設定
		data_->progress = 0.0f;
		data_->impactX = 0.5f;
		data_->impactY = 0.5f;
		data_->crackDensity = 15.0f;
		data_->dispersion = 1.0f;
		data_->rotation = 1.0f;
		data_->fadeOut = 0.0f;
		data_->randomSeed = 0.0f;
	}

	///-------------------------------------------///
	/// 描画前処理
	///-------------------------------------------///
	void ShatterGlassEffect::PreDraw(ID3D12GraphicsCommandList* commandList, D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle) {
		RenderPass::PreDraw(commandList, dsvHandle);
	}

	///-------------------------------------------///
	/// 描画
	///-------------------------------------------///
	void ShatterGlassEffect::Draw(ID3D12GraphicsCommandList* commandList) {

		// パイプラインの設定
		Service::Render::SetPSO(commandList, PipelineType::ShatterGlass, BlendMode::kBlendModeNone);

		commandList->SetGraphicsRootConstantBufferView(2, buffer_->GetBuffer()->GetGPUVirtualAddress());

		// テクスチャとパラメータをセット
		commandList->SetGraphicsRootDescriptorTable(0, inputTexture_->GetSRVHandle());
		Service::Render::SetGraphicsRootDescriptorTable(commandList, 1, textureKeyName_);

		// 頂点3つを描画（フルスクリーン三角形）
		commandList->DrawInstanced(3, 1, 0, 0);
	}

	///-------------------------------------------///
	/// ImGui情報
	///-------------------------------------------///
	void ShatterGlassEffect::ImGuiInfo() {
	#ifdef USE_IMGUI
		// ガラス破砕の進行度と描画パラメーターを調整する。
		if (ImGui::TreeNode("Shatter Glass Parameters")) {
			ImGui::SliderFloat("Progress", &data_->progress, 0.0f, 1.0f);
			ImGui::SliderFloat("Impact X", &data_->impactX, 0.0f, 1.0f);
			ImGui::SliderFloat("Impact Y", &data_->impactY, 0.0f, 1.0f);
			ImGui::SliderFloat("Crack Density", &data_->crackDensity, 5.0f, 50.0f);
			ImGui::SliderFloat("Dispersion", &data_->dispersion, 0.0f, 3.0f);
			ImGui::SliderFloat("Rotation", &data_->rotation, 0.0f, 5.0f);
			ImGui::SliderFloat("Fade Out", &data_->fadeOut, 0.0f, 1.0f);

			if (ImGui::Button("Reset")) {
				data_->progress = 0.0f;
				data_->impactX = 0.5f;
				data_->impactY = 0.5f;
				data_->crackDensity = 15.0f;
				data_->dispersion = 1.0f;
				data_->rotation = 1.0f;
				data_->fadeOut = 0.0f;
			}

			ImGui::TreePop();
		}
	#endif
	}

	///-------------------------------------------///
	/// 新しいランダムパターンを生成
	///-------------------------------------------///
	void ShatterGlassEffect::GenerateNewPattern() {
		// 0.0 ~ 1000.0 の範囲でランダムなシード値を生成
		data_->randomSeed = static_cast<float>(rand() % 10000) / 10.0f;
	}
}