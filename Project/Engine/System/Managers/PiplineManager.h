#pragma once
///===Include===///
// Engine
#include "Engine/DataInfo/PipelineStateObjectType.h"
#include "Engine/Graphics/Pipeline/GS/GSPSOCommon.h"
#include "Engine/Graphics/Pipeline/CS/CSPSOCommon.h"
#include "Engine/Graphics/Pipeline/GS/Compiler.h"
#include "Engine/Graphics/Pipeline/CS/CSCompiler.h"
// c++
#include <unordered_map>
#include <memory>
#include <utility> // std::pair
#include <functional> // std::hash

///-------------------------------------------///
    /// std::pair 用のハッシュ関数を特殊化
    ///-------------------------------------------///
namespace std {
    template <>
    struct hash<std::pair<MiiEngine::PipelineType, MiiEngine::BlendMode>> {
        /// <summary>
        /// パイプラインを識別するキーのハッシュ値を計算する。
        /// </summary>
        size_t operator()(const std::pair<MiiEngine::PipelineType, MiiEngine::BlendMode>& p) const noexcept {
            size_t h1 = std::hash<int>()(static_cast<int>(p.first));   // PipelineType のハッシュ値
            size_t h2 = std::hash<int>()(static_cast<int>(p.second)); // BlendMode のハッシュ値
            return h1 ^ (h2 << 1); // ハッシュ値を組み合わせる（XOR とシフト）
        }
    };

    template <>
    struct hash<std::pair<MiiEngine::CSPipelineType, std::wstring>> {
        /// <summary>
        /// パイプラインを識別するキーのハッシュ値を計算する。
        /// </summary>
        size_t operator()(const std::pair<MiiEngine::CSPipelineType, std::wstring>& p) const noexcept {
            size_t h1 = std::hash<int>()(static_cast<int>(p.first));   // CSPipelineType のハッシュ値
            size_t h2 = std::hash<std::wstring>()(p.second);          // std::wstring のハッシュ値
			return h1 ^ (h2 << 1); // ハッシュ値を組み合わせる（XOR とシフト）
        }
    };
}

namespace MiiEngine {
    /// ===前方宣言=== ///
    class DXCommon;

    ///=====================================================///
    /// PipeLineManager
    ///=====================================================///
    class PipelineManager {
    public:
        /// <summary>
        /// コンストラクタ、デストラクタ
        /// </summary>
        PipelineManager();

        /// <summary>
        /// デストラクタ。
        /// </summary>
        ~PipelineManager();

        /// <summary>
        /// 初期化処理
        /// </summary>
        /// <param name="dxCommon">初期化する DXCommon オブジェクトへのポインタ。</param>
        void Initialize(DXCommon* dxCommon);

    public: ///===Setter===///
        // PSO（PipelineStateObject）の設定処理
        void SetPipeline(ID3D12GraphicsCommandList* commandList, PipelineType type, BlendMode mode, D3D12_PRIMITIVE_TOPOLOGY topology);
        // コマンドリストにコンピュートシェーダーパイプラインを設定します。
        void SetCSPipeline(ID3D12GraphicsCommandList* commandList, CSPipelineType type, const std::wstring& kernelName);

    private: ///===メンバ変数===///
        /// パイプラインの管理
        // Graphicsパイプライン
        std::unordered_map<std::pair<PipelineType, BlendMode>, std::unique_ptr<GSPSOCommon>> graphicsPipelines_;
        // Computeパイプライン
        std::unordered_map<std::pair<CSPipelineType, std::wstring>, std::unique_ptr<CSPSOCommon>> computePipelines_;

        /// ===Compiler=== ///
        // Compilerの管理
        std::unordered_map<PipelineType, std::unique_ptr<Compiler>> compiler_;
		// CSCompilerの管理
		std::unordered_map<CSPipelineType, std::unique_ptr<CSCompiler>> csCompiler_;

    private: ///===メンバ関数===///
        // 指定された PipelineType と BlendMode に基づいてパイプライン状態オブジェクトを取得
        GSPSOCommon* GetGSPipeline(PipelineType type, BlendMode mode);

        // 指定された種類の CSPSOCommon パイプラインへのポインタを取得します。
        CSPSOCommon* GetCSPipeline(CSPipelineType type, const std::wstring& kernelName);
    };
}