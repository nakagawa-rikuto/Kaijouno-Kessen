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

		ParticleSetUp() = default;
		~ParticleSetUp();

		/// <summary>
		/// 初期化処理
		/// </summary>
		/// <param name="filename">初期化に使用するファイルのパスまたは名前（const std::string&）。</param>
		/// <param name="kNumMaxInstance">許可される最大インスタンス数（const uint32_t）。</param>
		/// <param name="type">初期化対象の形状の種類を示す shapeType 値。</param>
		void Initialize(const std::string& filename, const uint32_t kNumMaxInstance, shapeType type);

		/// <summary>
		/// 描画処理
		/// </summary>
		/// <param name="instance">描画対象を示す uint32_t 型の識別子。関数内で変更されない（const）。</param>
		/// <param name="mode">描画時に使用するブレンドモードを指定する（BlendMode 型の値）。</param>
		void Draw(uint32_t instance, BlendMode mode, const Matrix4x4& viewProjection, const Vector3& cameraRotation);
		void Simulate(const ParticleStep& step);

	public: /// ===Setter=== ///

		// テクスチャ
		void SetTexture(const std::string& fileName);

	private:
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
		/// 円形の頂点バッファを設定
		/// </summary>
		void SetVertexBufferCircle();

		/// <summary>
		/// 円柱の頂点バッファを設定
		/// </summary>
		void SetVertexBufferCylinder();
	};
}

