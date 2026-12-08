#pragma once
/// ===Include=== ///
// Buffer
#include "Engine/Graphics/3d/Base/VertexBuffer3D.h"
#include "Engine/Graphics/3d/Base/IndexBuffer3D.h"
#include "ParticleCommon.h"
// Pipeline
#include "Engine/DataInfo/PipelineStateObjectType.h"
// c++
#include <memory>

namespace MiiEngine {
	///=====================================================///
	/// Particle共通描画設定
	///=====================================================///
	class ParticleSetUp {
	public:
		// 形状生成と呼び出し元の長さ換算で共有する円柱の高さ
		static constexpr float kCylinderHeight = 3.0f;

		/// <summary>
		/// パーティクル描画リソースを初期化前の状態にする。
		/// </summary>
		ParticleSetUp() = default;

		/// <summary>
		/// メッシュと粒子の GPU リソースを解放する。
		/// </summary>
		~ParticleSetUp();

		/// <summary>
		/// 指定形状の頂点・インデックスと GPU 粒子バッファを用意する。
		/// </summary>
		/// <param name="filename">初期化に使用するファイルのパスまたは名前（const std::string&）。</param>
		/// <param name="kNumMaxInstance">許可される最大インスタンス数（const uint32_t）。</param>
		/// <param name="type">初期化対象の形状の種類を示す shapeType 値。</param>
		void Initialize(const std::string& filename, const uint32_t kNumMaxInstance, shapeType type);

		/// <summary>
		/// メッシュ、粒子バッファ、カメラ、テクスチャを設定してインスタンス描画する。
		/// </summary>
		/// <param name="instance">描画する粒子のインスタンス数。</param>
		/// <param name="mode">描画時に使用するブレンドモードを指定する（BlendMode 型の値）。</param>
		void Draw(uint32_t instance, BlendMode mode, const Matrix4x4& viewProjection, const Vector3& cameraRotation);

		/// <summary>
		/// 現在のコマンドリストに粒子の GPU 更新を記録する。
		/// </summary>
		void Simulate(const ParticleStep& step);

	public: /// ===Setter=== ///
		/// <summary>
		/// 描画時に参照するテクスチャの名前を設定する。
		/// </summary>
		void SetTexture(const std::string& fileName);

	private:
		// バッファの確保と形状生成で同じ分割数を使う。
		static constexpr uint32_t kRingDivide_ = 32;
		static constexpr uint32_t kCylinderDivide_ = 32;

		/// ===バッファリソース=== ///
		std::unique_ptr<VertexBuffer3D> vertex_;
		std::unique_ptr<IndexBuffer3D> index_;
		std::unique_ptr<ParticleCommon> common_;

		/// ===バッファリソース内のデータを指すポインタ=== ///
		VertexData3D* vertexData_ = nullptr;
		uint32_t* indexData_ = nullptr;

		/// ===バッファビュー=== ///
		D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
		D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

		/// ===モデルデータ=== ///
		ModelData modelData_;

	private:
		/// <summary>
		/// リングを分割し、各区画の頂点と三角形を書き込む。
		/// </summary>
		void SetVertexBufferCircle();

		/// <summary>
		/// 円柱の側面を分割し、各区画の頂点と三角形を書き込む。
		/// </summary>
		void SetVertexBufferCylinder();
	};
}
