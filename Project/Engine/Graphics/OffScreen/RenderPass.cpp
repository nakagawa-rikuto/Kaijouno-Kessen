///===Include===///
// 対応するヘッダー
#include "RenderPass.h"

namespace MiiEngine {
	///-------------------------------------------///
	/// Setter
	///-------------------------------------------///
	void RenderPass::SetInputTexture(std::shared_ptr<RenderTexture> inputTexture) { inputTexture_ = inputTexture; }

	///-------------------------------------------///
	/// 描画
	///-------------------------------------------///
	void RenderPass::PreDraw(ID3D12GraphicsCommandList* commandList, D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle) {
		// RenderTargetの設定
		D3D12_CPU_DESCRIPTOR_HANDLE rtvHandel = outputTexture_->GetRTVHandle();
		commandList->OMSetRenderTargets(1, &rtvHandel, false, &dsvHandle);

		// RenderTextureのクリア
		outputTexture_->Clear(commandList);
	}
}