///===Include===///
// 対応するヘッダー
#include "DissolveEffect.h"
// Service
#include "Service/Render.h"
// ImGui
#ifdef USE_IMGUI
// 外部ライブラリ・Windows SDK
#include <imgui.h>
#endif

namespace MiiEngine {
	///-------------------------------------------///
	/// Setter
	///-------------------------------------------///
	void DissolveEffect::SetData(DissolveData data) {
		data_->threshold = data.threshold;
		data_->edgeStart = data.edgeStart;
		data_->edgeEnd = data.edgeEnd;
		data_->edgeColor = data.edgeColor;
	}

	///-------------------------------------------///
	/// テクスチャの設定
	///-------------------------------------------///
	void DissolveEffect::SetTexture(std::string& textureKeyName) {
		textureKeyName_ = textureKeyName;
	}

	///-------------------------------------------///
	/// 初期化　
	///-------------------------------------------///
	void DissolveEffect::Initialize(ID3D12Device* device, std::shared_ptr<RenderTexture> RenderTexture) {
		// RenderTextureを取得
		outputTexture_ = RenderTexture;

		// テクスチャ名を設定
		textureKeyName_ = "noise0";

		// bufferの作成
		buffer_ = std::make_unique<BufferBase>();
		buffer_->Create(device, sizeof(DissolveData));
		buffer_->GetBuffer()->Map(0, nullptr, reinterpret_cast<void**>(&data_));

		// Dissolveエフェクトのデータを初期化
		data_->edgeColor = { 1.0f, 0.4f, 0.3f }; // エッジ色を白に設定
		data_->threshold = 0.5f; // デフォルトの閾値
		data_->edgeStart = 0.5f; // エッジの開始位置
		data_->edgeEnd = 0.53f; // エッジの終了位置
	}

	///-------------------------------------------///
	/// 描画前処理
	///-------------------------------------------///
	void DissolveEffect::PreDraw(ID3D12GraphicsCommandList* commandList, D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle) {
		RenderPass::PreDraw(commandList, dsvHandle);
	}

	///-------------------------------------------///
	/// 描画
	///-------------------------------------------///
	void DissolveEffect::Draw(ID3D12GraphicsCommandList* commandList) {
		// パイプラインの設定
		Service::Render::SetPSO(commandList, PipelineType::Dissolve, BlendMode::kBlendModeNone);

		// dataの設定
		commandList->SetGraphicsRootConstantBufferView(2, buffer_->GetBuffer()->GetGPUVirtualAddress());

		// Textureの設定
		commandList->SetGraphicsRootDescriptorTable(0, inputTexture_->GetSRVHandle());
		Service::Render::SetGraphicsRootDescriptorTable(commandList, 1, textureKeyName_);

		// 頂点3つを描画
		commandList->DrawInstanced(3, 1, 0, 0);
	}

	///-------------------------------------------///
	/// ImGui情報
	///-------------------------------------------///
	void DissolveEffect::ImGuiInfo() {
#ifdef USE_IMGUI
		// ImGuiの描画
		ImGui::Text("Dissolve Effect");
		ImGui::SliderFloat("Threshold", &data_->threshold, 0.0f, 1.0f);
		ImGui::SliderFloat("Edge Start", &data_->edgeStart, 0.0f, 1.0f);
		ImGui::SliderFloat("Edge End", &data_->edgeEnd, 0.0f, 1.0f);
		ImGui::ColorEdit3("Edge Color", &data_->edgeColor.x);

		// テクスチャ切り替え
		static const char* textureOptions[] = { "noise0", "noise1" };
		static int currentTextureIndex = 0;

		// 現在のテクスチャ名からインデックスを取得（初回だけ）
		if (textureKeyName_ == "noise1") currentTextureIndex = 1;

		if (ImGui::Combo("Dissolve Mask", &currentTextureIndex, textureOptions, IM_ARRAYSIZE(textureOptions))) {
			// 選択が変わったときのみ SetTexture を呼ぶ
			std::string selectedTexture = textureOptions[currentTextureIndex];
			SetTexture(selectedTexture);
		}
#endif // USE_IMGUI
	}
}
