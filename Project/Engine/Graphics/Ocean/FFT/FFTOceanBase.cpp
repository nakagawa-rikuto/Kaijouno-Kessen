#include "FFTOceanBase.h"
// CameraCommon
#include "Engine/Camera/Base/CameraCommon.h"
// SRVManager
#include "Engine/System/Managers/SRVManager.h"
#include "Engine/System/Managers/DSVManager.h"
#include "Engine/Graphics/OffScreen/OffScreenRenderer.h"
#include "Math/MatrixMath.h"
// Service
#include "Service/Locator.h"
#include "Service/Render.h"
// C++
#include <cassert>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace MiiEngine {
	///-------------------------------------------/// 
	/// デストラクタ
	///-------------------------------------------///
	FFTOceanBase::~FFTOceanBase() {
		// Unmapしてからリセット
		if (transformBuffer_ && transformBuffer_->GetBuffer()) {
			transformBuffer_->GetBuffer()->Unmap(0, nullptr);
		} 
		if (oceanBuffer_ && oceanBuffer_->GetBuffer()) {
			oceanBuffer_->GetBuffer()->Unmap(0, nullptr);
		}
		transformBuffer_.reset();
		oceanBuffer_.reset();
		if (sceneSrvIndex_ != 0) {
			srvManager_->Free(sceneSrvIndex_);
			srvManager_->Free(sceneSrvIndex_ + 1);
			srvManager_->Free(sceneSrvIndex_ + 2);
		}
	}

	///-------------------------------------------/// 
	/// 初期化
	///-------------------------------------------///
	void FFTOceanBase::Initialize(ID3D12Device* device) {
		assert(device);

		srvManager_ = Service::Locator::GetSRVManager();

		// 水面を描く直前の色と深度を別リソースに保存する。
		auto createSceneCopy = [device](ID3D12Resource* source, ID3D12Resource** copy) {
			const auto desc = source->GetDesc();
			D3D12_HEAP_PROPERTIES heap{};
			heap.Type = D3D12_HEAP_TYPE_DEFAULT;
			const HRESULT hr = device->CreateCommittedResource(
				&heap, D3D12_HEAP_FLAG_NONE, &desc,
				D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, IID_PPV_ARGS(copy));
			if (FAILED(hr)) {
				throw std::runtime_error("Failed to create a scene texture for shallow water");
			}
		};
		auto* sceneColor = Service::Locator::GetOffScreenRenderer()->GetSceneBuffer();
		auto* sceneDepth = Service::Locator::GetDSVManager()->GetDepthBuffer(0);
		createSceneCopy(sceneColor, sceneColorCopy_.GetAddressOf());
		createSceneCopy(sceneDepth, sceneDepthCopy_.GetAddressOf());
		createSceneCopy(sceneDepth, sceneWithWaterDepthCopy_.GetAddressOf());
		sceneSrvIndex_ = srvManager_->AllocateContiguous(3);
		srvManager_->CreateSRVForTexture2D(sceneSrvIndex_, sceneColorCopy_.Get(), sceneColor->GetDesc().Format, 1);
		srvManager_->CreateSRVForTexture2D(sceneSrvIndex_ + 1, sceneDepthCopy_.Get(), DXGI_FORMAT_R24_UNORM_X8_TYPELESS, 1);
		srvManager_->CreateSRVForTexture2D(sceneSrvIndex_ + 2, sceneWithWaterDepthCopy_.Get(), DXGI_FORMAT_R24_UNORM_X8_TYPELESS, 1);

		// OceanRenderCBバッファ生成
		oceanBuffer_ = std::make_unique<BufferBase>();
		oceanBuffer_->Create(device, sizeof(OceanRenderCB));

		void* oceanMapped = nullptr;
		oceanBuffer_->GetBuffer()->Map(0, nullptr, &oceanMapped);
		oceanRenderCBData_ = static_cast<OceanRenderCB*>(oceanMapped);

		// TransformCBバッファ生成
		transformBuffer_ = std::make_unique<BufferBase>();
		transformBuffer_->Create(device, sizeof(TransformCB));

		void* transformMapped = nullptr;
		transformBuffer_->GetBuffer()->Map(0, nullptr, &transformMapped);
		transformCBData_ = static_cast<TransformCB*>(transformMapped);

		// 初期値書き込み
		WriteOceanRenderCB();
	}

	///-------------------------------------------/// 
	/// 更新
	///-------------------------------------------///
	void FFTOceanBase::Update(float spectrumGridWidth) {
		if (camera_) {
			oceanRenderCB_.inverseViewProjection = Math::Inverse4x4(camera_->GetViewProjectionMatrix());
			oceanRenderCB_.waterView = camera_->GetViewMatrix();
			oceanRenderCB_.viewProjection = camera_->GetViewProjectionMatrix();
		}
		WriteTransformCB(spectrumGridWidth);
		UpdateWaterline();
		WriteOceanRenderCB();
	}

	void FFTOceanBase::UpdateSurface(const GerstnerWaveSettings* waves, std::span<const OceanWaveEvent> events) {
		oceanRenderCB_.gerstnerActive = waves ? 1.0f : 0.0f;
		waveHeightBound_ = 0.0f;
		lateralDisplacement_ = 0.0f;
		if (!waves) return;

		auto& transform = transformFrame_;
		constexpr float twoPi = 6.28318530718f;
		float totalSteepness = 0.0f;
		for (int i = 0; i < 3; ++i) {
			if (waves[i].amplitude > 0.0f) totalSteepness += (std::max)(waves[i].steepness, 0.0f);
			waveHeightBound_ += std::abs(waves[i].amplitude);
		}
		const float steepnessScale = totalSteepness > 0.75f ? 0.75f / totalSteepness : 1.0f;
		for (int i = 0; i < 3; ++i) {
			const auto& wave = waves[i];
			const float angle = wave.directionDegrees * (twoPi / 360.0f);
			const float k = twoPi / (std::max)(wave.wavelength, 1.0f);
			transform.gerstnerWaves[i] = {std::cos(angle), std::sin(angle), wave.amplitude, k};
			gerstnerPhaseSpeeds_[i] = k * wave.speed;
			transform.gerstnerPhases[i] = std::remainder(-gerstnerPhaseSpeeds_[i] * oceanRenderCB_.foamTime, twoPi);
			transform.gerstnerHorizontal[i] = wave.amplitude > 0.0f
				? (std::min)(wave.amplitude, (std::max)(wave.steepness, 0.0f) * steepnessScale / k) : 0.0f;
			lateralDisplacement_ += transform.gerstnerHorizontal[i];
		}

		transform.waveEventCount = static_cast<uint32_t>(events.size());
		for (uint32_t i = 0; i < transform.waveEventCount; ++i) {
			const auto& event = events[i];
			const float remaining = 1.0f - event.age / event.lifetime;
			const float attack = std::clamp(event.age / (std::min)(0.15f, event.lifetime * 0.25f), 0.0f, 1.0f);
			const float amplitude = event.amplitude * remaining * attack * attack * (3.0f - 2.0f * attack);
			transform.waveEvents[i] = {event.center.x, event.center.y, event.speed * event.age, amplitude};
			const bool directional = event.width > 0.0f;
			const float inverseHalfLength = directional ? 2.0f / event.length : 1.0f / (event.length * 1.25f);
			transform.waveEventShape[i] = {inverseHalfLength, directional ? 0.0f : twoPi / event.length, event.speed, 0.0f};
			transform.waveEventFootprint[i] = {event.direction.x, event.direction.y, directional ? 2.0f / event.width : 0.0f, 0.0f};
			waveHeightBound_ += std::abs(amplitude);
		}
	}

	void FFTOceanBase::UpdateWaterline() {
		auto& render = oceanRenderCB_;
		render.cameraWaterDepth = 0.0f;
		render.nearPlaneWaterline = 0.0f;
		if (!camera_ || render.gerstnerActive <= 0.5f) return;
		const auto& transform = transformFrame_;
		render.waterCameraPosition = transform.cameraPos;
		render.waterSurfaceY = worldMatrix_.m[3][1];
		const auto& world = worldMatrix_.m;
		const float determinant = world[0][0] * world[2][2] - world[0][2] * world[2][0];
		if (std::abs(determinant) <= 1e-6f) return;
		const float offsetX = transform.cameraPos.x - world[3][0];
		const float offsetZ = transform.cameraPos.z - world[3][2];
		const float localX = std::abs((offsetX * world[2][2] - offsetZ * world[2][0]) / determinant);
		const float localZ = std::abs((world[0][0] * offsetZ - world[0][2] * offsetX) / determinant);

		// カメラの中心が水上でも、ニアクリップ面の一部は水中に入り得る。
		// 四隅を使い、視野角やニアクリップの変更にも追従する。
		float nearPlaneVerticalSpan = 0.0f;
		float nearPlaneReach = 0.0f;
		const float corners[] = {-1.0f, 1.0f};
		for (float ndcX : corners) {
			for (float ndcY : corners) {
				const Vector3 corner = Math::TransformCoordinates(
					{ndcX, ndcY, 0.0f}, render.inverseViewProjection);
				nearPlaneVerticalSpan = (std::max)(nearPlaneVerticalSpan, std::abs(corner.y - transform.cameraPos.y));
				nearPlaneReach = (std::max)(nearPlaneReach,
					std::hypot(corner.x - transform.cameraPos.x, corner.z - transform.cameraPos.z));
			}
		}
		const float worldMargin = (nearPlaneReach + lateralDisplacement_) / std::abs(determinant);
		const float marginX = worldMargin * std::hypot(world[2][2], world[2][0]);
		const float marginZ = worldMargin * std::hypot(world[0][0], world[0][2]);
		if (localX > 0.5f + marginX || localZ > 0.5f + marginZ) return;

		const float meanDepth = render.waterSurfaceY - transform.cameraPos.y;
		render.cameraWaterDepth = localX <= 0.5f && localZ <= 0.5f ? meanDepth : 0.0f;
		const bool nearSurface = std::abs(meanDepth) <= waveHeightBound_ + nearPlaneVerticalSpan;
		const bool nearEdge = localX >= 0.5f - marginX || localZ >= 0.5f - marginZ;
		render.nearPlaneWaterline = (nearSurface || (meanDepth > 0.0f && nearEdge)) ? 1.0f : 0.0f;
	}

	std::optional<OceanSurfaceSample> FFTOceanBase::SampleSurface(const Vector2& worldXZ) const {
		const auto& frame = transformFrame_;
		const bool gerstner = oceanRenderCB_.gerstnerActive > 0.5f;
		Vector2 origin = worldXZ;
		const auto phase = [&frame](int i, const Vector2& xz) {
			const auto& wave = frame.gerstnerWaves[i];
			return wave.w * (wave.x * xz.x + wave.y * xz.y) + frame.gerstnerPhases[i];
		};
		// GerstnerSurface.hlsli と同じ逆算で、水平変位後の水面位置を求める。
		if (gerstner) {
			for (int iteration = 0; iteration < 16; ++iteration) {
				Vector2 offset{};
				for (int i = 0; i < 3; ++i) {
					const float displacement = frame.gerstnerHorizontal[i] * std::cos(phase(i, origin));
					offset.x += frame.gerstnerWaves[i].x * displacement;
					offset.y += frame.gerstnerWaves[i].y * displacement;
				}
				const Vector2 next{worldXZ.x - offset.x, worldXZ.y - offset.y};
				const Vector2 delta{next.x - origin.x, next.y - origin.y};
				origin = next;
				if (delta.x * delta.x + delta.y * delta.y < 1e-8f) break;
			}
		}

		const auto& world = worldMatrix_.m;
		const float determinant = world[0][0] * world[2][2] - world[0][2] * world[2][0];
		if (std::abs(determinant) <= 1e-6f) return std::nullopt;
		const float x = origin.x - world[3][0];
		const float z = origin.y - world[3][2];
		const float localX = (x * world[2][2] - z * world[2][0]) / determinant;
		const float localZ = (world[0][0] * z - world[0][2] * x) / determinant;
		if (std::abs(localX) > 0.5f || std::abs(localZ) > 0.5f) return std::nullopt;

		OceanSurfaceSample sample{world[3][1], {}};
		if (!gerstner) return sample; // FFT の変位は GPU にあるため平均水位を使う。
		for (int i = 0; i < 3; ++i) {
			const auto& wave = frame.gerstnerWaves[i];
			const float crest = std::sin(phase(i, origin));
			const float steepness = frame.gerstnerHorizontal[i] * wave.w;
			const float orbitalSpeed = frame.gerstnerHorizontal[i] * gerstnerPhaseSpeeds_[i];
			// 往復する水平速度に、波の進行方向への弱いストークスドリフトを加える。
			const float speed = orbitalSpeed * (crest + 0.5f * steepness);
			sample.height += wave.z * crest;
			sample.horizontalVelocity.x += wave.x * speed;
			sample.horizontalVelocity.y += wave.y * speed;
		}
		for (uint32_t i = 0; i < frame.waveEventCount; ++i) {
			const auto& wave = frame.waveEvents[i];
			const auto& shape = frame.waveEventShape[i];
			const auto& footprint = frame.waveEventFootprint[i];
			const float dx = origin.x - wave.x;
			const float dz = origin.y - wave.y;
			if (footprint.z > 0.0f) {
				// GerstnerSurface.hlsli と同じ縦断面と横幅の減衰で高さを求める。
				const float along = (dx * footprint.x + dz * footprint.y - wave.z) * shape.x;
				const float across = (dz * footprint.x - dx * footprint.y) * footprint.z;
				if (std::abs(along) >= 1.0f || std::abs(across) >= 1.0f) continue;

				const float window = 1.0f - along * along;
				const float edge = std::clamp((std::abs(across) - 0.65f) / 0.35f, 0.0f, 1.0f);
				const float span = 1.0f - edge * edge * (3.0f - 2.0f * edge);
				const float height = wave.w * window * window * span;
				const float pushSpeed = shape.z * (std::min)(2.5f * height * shape.x, 0.85f);
				sample.height += height;
				sample.horizontalVelocity.x += footprint.x * pushSpeed;
				sample.horizontalVelocity.y += footprint.y * pushSpeed;
				continue;
			}

			const float smoothing = 0.12f / shape.x;
			const float distance = std::sqrt(dx * dx + dz * dz + smoothing * smoothing);
			const float offset = distance - smoothing - wave.z;
			const float u = offset * shape.x;
			if (std::abs(u) < 1.0f) {
				const float window = 1.0f - u * u;
				const float crest = wave.w * window * window * std::cos(offset * shape.y);
				const float signedSteepness = crest * shape.y;
				const float orbitalSpeed = signedSteepness * shape.z;
				const float drift = 0.5f * std::abs(orbitalSpeed) * (std::min)(std::abs(signedSteepness), 0.75f);
				const float radialSpeed = (orbitalSpeed + drift) / distance;
				sample.height += crest;
				sample.horizontalVelocity.x += dx * radialSpeed;
				sample.horizontalVelocity.y += dz * radialSpeed;
			}
		}
		return sample;
	}

	void FFTOceanBase::CaptureScene(ID3D12GraphicsCommandList* commandList, bool afterWater) {
		if (oceanRenderCB_.useShallowWater <= 0.5f && oceanRenderCB_.gerstnerActive <= 0.5f) {
			return;
		}

		auto* color = Service::Locator::GetOffScreenRenderer()->GetSceneBuffer();
		auto* depth = Service::Locator::GetDSVManager()->GetDepthBuffer(0);
		auto* depthCopy = afterWater ? sceneWithWaterDepthCopy_.Get() : sceneDepthCopy_.Get();
		D3D12_RESOURCE_BARRIER barriers[4]{};
		auto transition = [](ID3D12Resource* resource, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after) {
			D3D12_RESOURCE_BARRIER barrier{};
			barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
			barrier.Transition = {resource, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, before, after};
			return barrier;
		};
		barriers[0] = transition(color, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
		barriers[1] = transition(depth, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_COPY_SOURCE);
		barriers[2] = transition(sceneColorCopy_.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
		barriers[3] = transition(depthCopy, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
		commandList->ResourceBarrier(_countof(barriers), barriers);
		commandList->CopyResource(sceneColorCopy_.Get(), color);
		commandList->CopyResource(depthCopy, depth);
		for (auto& barrier : barriers) {
			const auto before = barrier.Transition.StateBefore;
			barrier.Transition.StateBefore = barrier.Transition.StateAfter;
			barrier.Transition.StateAfter = before;
		}
		commandList->ResourceBarrier(_countof(barriers), barriers);
	}

	///-------------------------------------------/// 
	/// バインド
	///-------------------------------------------///
	void FFTOceanBase::Bind(ID3D12GraphicsCommandList* commandList) {
		assert(commandList);
		assert(oceanBuffer_);
		assert(transformBuffer_);

		// SRVManagerからヒープを取得, 設定
		ID3D12DescriptorHeap* heaps[] = { srvManager_->GetDescriptorHeap() };
		commandList->SetDescriptorHeaps(1, heaps);

		// TransformCB（VS）
		commandList->SetGraphicsRootConstantBufferView(0, transformBuffer_->GetBuffer()->GetGPUVirtualAddress());
		// OceanRenderCB（PS）
		commandList->SetGraphicsRootConstantBufferView(1, oceanBuffer_->GetBuffer()->GetGPUVirtualAddress());
		/// ===テクスチャ３つは、FFTOceanRendererでバインド=== ///
		// [2] t0:DisplaceMap, t1:NormalFoamMap
		commandList->SetGraphicsRootDescriptorTable(2, srvManager_->GetGPUDescriptorHandle(srvDisplaceIndex_));
		// [3] t2:RippleTexture
		commandList->SetGraphicsRootDescriptorTable(3, srvManager_->GetGPUDescriptorHandle(srvRippleIndex_));
		// [4] t3:FoamTexture
		Service::Render::SetGraphicsRootDescriptorTable(commandList, 4, foamTextureName_);
		// [5] t4:Environment cubemap
		Service::Render::SetGraphicsRootDescriptorTable(commandList, 5, environmentMapName_);
		commandList->SetGraphicsRootDescriptorTable(6, srvManager_->GetGPUDescriptorHandle(sceneSrvIndex_));
	}

	///-------------------------------------------/// 
	/// Getter
	///-------------------------------------------///
	// OceanRenderCBの取得
	OceanRenderCB& FFTOceanBase::GetOceanRenderCB() {return oceanRenderCB_;}
	// TileScaleの取得
	float FFTOceanBase::GetTileScale() const {return tileScale_;}
	// Sizeの取得
	float FFTOceanBase::GetSize() const { return size_; }

	///-------------------------------------------/// 
	/// Setter
	///-------------------------------------------///
	// Cameraの設定
	void FFTOceanBase::SetCamera(CameraCommon* camera) {camera_ = camera;}
	// OceanRenderCBの設定
	void FFTOceanBase::SetOceanRenderCB(const OceanRenderCB& data) {oceanRenderCB_ = data;}
	// ワールド行列の設定
	void FFTOceanBase::SetWorldMatrix(const Matrix4x4& world) {worldMatrix_ = world;}
	// タイルスケールの設定
	void FFTOceanBase::SetTileScale(float tileScale) {tileScale_ = tileScale;}
	// サイズの設定
	void FFTOceanBase::SetSize(float size) {size_ = size;}
	// CS側のSRVインデックスを受け取る
	void FFTOceanBase::SetDisplaceSRVIndex(uint32_t index) { srvDisplaceIndex_ = index; }
	// CS側のSRVインデックスを受け取る
	void FFTOceanBase::SetNormalFoamSRVIndex(uint32_t index) { srvNormalFoamIndex_ = index; }
	// CS側のSRVインデックスを受け取る
	void FFTOceanBase::SetRippleSRVIndex(uint32_t index) { srvRippleIndex_ = index; }
	// 泡テクスチャ名の設定
	void FFTOceanBase::SetFoamTextureName(const std::string& name) { foamTextureName_ = name; }
	void FFTOceanBase::SetEnvironmentMapName(const std::string& name) { environmentMapName_ = name; }

	///-------------------------------------------/// 
	/// OceanRenderCBの書き込み処理
	///-------------------------------------------///
	void FFTOceanBase::WriteOceanRenderCB() {
		if (oceanRenderCBData_) {
			*oceanRenderCBData_ = oceanRenderCB_;
		}
	}

	///-------------------------------------------/// 
	/// TransformCBの書き込み処理
	///-------------------------------------------///
	void FFTOceanBase::WriteTransformCB(float spectrumGridWidth) {
		if (!transformCBData_ || !camera_) {
			return;
		}
		auto& frame = transformFrame_;
		frame.world = worldMatrix_;
		frame.view = camera_->GetViewMatrix();
		frame.projection = camera_->GetProjectionMatrix();
		const Matrix4x4& cameraWorld = camera_->GetWorldMatrix();
		frame.cameraPos = {cameraWorld.m[3][0], cameraWorld.m[3][1], cameraWorld.m[3][2]};
		frame.size = size_;
		frame.tileScale = tileScale_;
		frame.longWaveAmplitude = oceanRenderCB_.longWaveAmplitude;
		frame.longWaveCycles = oceanRenderCB_.longWaveCycles;
		frame.longWaveSpeed = oceanRenderCB_.longWaveSpeed;
		frame.time = oceanRenderCB_.foamTime;
		frame.spectrumGridWidth = spectrumGridWidth;
		*transformCBData_ = frame;
	}
}
