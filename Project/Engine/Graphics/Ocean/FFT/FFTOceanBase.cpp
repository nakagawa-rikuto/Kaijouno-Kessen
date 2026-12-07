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
	namespace {
		struct FoamStepConstants {
			Vector2 currentOrigin;
			Vector2 previousOrigin;
			float regionSize;
			float deltaTime;
			float halfLife;
			uint32_t hasHistory;
			float previousRegionSize;
		};
		static_assert(sizeof(FoamStepConstants) == 9 * sizeof(uint32_t));

		///-------------------------------------------///
		/// シェーダーと同じハッシュで格子点のノイズ値を生成する
		///-------------------------------------------///
		float SwellNoiseCorner(int32_t x, int32_t z, uint32_t seed) {
			uint32_t hash = static_cast<uint32_t>(x) * 0x8da6b343u ^ static_cast<uint32_t>(z) * 0xd8163841u ^ seed;
			hash = (hash ^ (hash >> 16)) * 0x7feb352du;
			hash = (hash ^ (hash >> 15)) * 0x846ca68bu;
			hash ^= hash >> 16;
			return static_cast<float>(hash & 0xffffu) * (2.0f / 65535.0f) - 1.0f;
		}

		///-------------------------------------------///
		/// 周囲の４格子点を補間して平滑なノイズ値を求める
		///-------------------------------------------///
		float SwellValueNoise(const Vector2& xz, float frequency, uint32_t seed) {
			const float x = xz.x * frequency;
			const float z = xz.y * frequency;
			const int32_t ix = static_cast<int32_t>(std::floor(x));
			const int32_t iz = static_cast<int32_t>(std::floor(z));
			const float fx = x - static_cast<float>(ix);
			const float fz = z - static_cast<float>(iz);
			const float wx = fx * fx * (3.0f - 2.0f * fx);
			const float wz = fz * fz * (3.0f - 2.0f * fz);

			// X 方向に補間した上下２組の値を Z 方向に補間する。
			const float low = std::lerp(SwellNoiseCorner(ix, iz, seed), SwellNoiseCorner(ix + 1, iz, seed), wx);
			const float high = std::lerp(SwellNoiseCorner(ix, iz + 1, seed), SwellNoiseCorner(ix + 1, iz + 1, seed), wx);
			return std::lerp(low, high, wz);
		}

		///-------------------------------------------///
		/// 周波数の異なる２層のノイズを合成する
		///-------------------------------------------///
		float SwellNoise(const Vector2& xz, float coarse, float fine, float blend, uint32_t seed) {
			return std::lerp(SwellValueNoise(xz, coarse, seed), SwellValueNoise(xz, fine, seed ^ 0x9e3779b9u), blend);
		}
	}

	///-------------------------------------------///
	/// 定数バッファのマップを解除し、シーンと泡のディスクリプタを解放する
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

		// シーンのコピー用と泡の履歴用のディスクリプタを解放する。
		if (sceneSrvIndex_ != 0) {
			srvManager_->Free(sceneSrvIndex_);
			srvManager_->Free(sceneSrvIndex_ + 1);
			srvManager_->Free(sceneSrvIndex_ + 2);
		}
		if (foamDescriptorBase_ != 0) {
			for (uint32_t i = 0; i < 4; ++i) srvManager_->Free(foamDescriptorBase_ + i);
		}
	}

	///-------------------------------------------///
	/// 泡の履歴、シーンのコピー、海面描画用の定数バッファを作る
	///-------------------------------------------///
	void FFTOceanBase::Initialize(ID3D12Device* device) {
		assert(device);

		srvManager_ = Service::Locator::GetSRVManager();
		InitializeFoam(device);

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

		// 色と描画前後の深度を連続する SRV に登録する。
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
	/// 泡の履歴を交互に読み書きするテクスチャとビューを作る
	///-------------------------------------------///
	void FFTOceanBase::InitializeFoam(ID3D12Device* device) {
		// シェーダーが読み書きする泡の履歴テクスチャの仕様を設定する。
		D3D12_RESOURCE_DESC texture{};
		texture.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		texture.Width = kFoamResolution_;
		texture.Height = kFoamResolution_;
		texture.DepthOrArraySize = 1;
		texture.MipLevels = 1;

		// R は泡の密度、GB は密度を掛けた XZ の移動速度。
		texture.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
		texture.SampleDesc.Count = 1;
		texture.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
		D3D12_HEAP_PROPERTIES heap{};
		heap.Type = D3D12_HEAP_TYPE_DEFAULT;
		D3D12_UNORDERED_ACCESS_VIEW_DESC uav{};
		uav.Format = texture.Format;
		uav.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;

		// ２枚の履歴テクスチャを作成し、それぞれの SRV と UAV を登録する。
		foamDescriptorBase_ = srvManager_->AllocateContiguous(4);
		for (uint32_t i = 0; i < 2; ++i) {
			const HRESULT hr = device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &texture,
				kFoamReadState_, nullptr, IID_PPV_ARGS(foamTextures_[i].GetAddressOf()));
			if (FAILED(hr)) throw std::runtime_error("Failed to create the ocean foam history texture");
			srvManager_->CreateSRVForTexture2D(foamDescriptorBase_ + i, foamTextures_[i].Get(), texture.Format, 1);
			device->CreateUnorderedAccessView(foamTextures_[i].Get(), nullptr, &uav,
				srvManager_->GetCPUDescriptorHandle(foamDescriptorBase_ + 2 + i));
		}
	}

	///-------------------------------------------///
	/// 泡の履歴を無効化し、次回の更新で履歴を作り直す
	///-------------------------------------------///
	void FFTOceanBase::ResetFoam() {
		// 次の更新は前回のテクスチャを参照せず、全セルを新しく書く。
		foamHistoryValid_ = false;
		oceanRenderCB_.foamHistoryEnabled = 0.0f;
	}

	///-------------------------------------------///
	/// カメラ周辺の泡の履歴を更新し、描画用の参照先を切り替える
	///-------------------------------------------///
	void FFTOceanBase::UpdateFoam(ID3D12GraphicsCommandList* commandList, float deltaTime, float halfLife) {
		if (!camera_ || (foamHistoryValid_ && deltaTime <= 0.0f)) return;
		const bool useFFT = oceanRenderCB_.gerstnerActive <= 0.5f;

		// 見下ろすときは視線と水面の交点に寄せ、画面手前の水面も範囲に含める。
		const auto& camera = transformFrame_.cameraPos;
		const auto& view = oceanRenderCB_.waterView.m;
		const float height = (std::max)(camera.y - oceanRenderCB_.waterSurfaceY, 0.0f);
		// FFT を上空から見るときは範囲を広げ、グリッドの解像度は一定に保つ。
		const float regionSize = useFFT ? std::clamp(std::ceil(height * (1.25f / 32.0f)) * 32.0f, kFoamRegionSize_, 1024.0f)
			: kFoamRegionSize_;
		const float cellSize = regionSize / static_cast<float>(kFoamResolution_);
		const float halfRegion = regionSize * 0.5f;
		const float downward = -view[1][2];
		const float lookAhead = (std::min)((useFFT ? 1.0f : 0.5f) * height / (std::max)(downward, 0.05f),
			useFFT ? regionSize : halfRegion * 0.5f)
			* std::clamp(downward / 0.15f, 0.0f, 1.0f);

		// 原点をセル単位で動かすと、重なる範囲の泡を再サンプリングでぼかさずに追跡できる。
		const Vector2 origin{
			std::floor((camera.x + view[0][2] * lookAhead) / cellSize) * cellSize - halfRegion,
			std::floor((camera.z + view[2][2] * lookAhead) / cellSize) * cellSize - halfRegion
		};

		// 新旧の記録範囲と経過時間を計算シェーダーに渡せる形にまとめる。
		const FoamStepConstants step{origin, foamHistoryOrigin_, regionSize,
			std::clamp(deltaTime, 0.0f, 0.1f), (std::max)(halfLife, 0.1f), foamHistoryValid_ ? 1u : 0u,
			foamHistoryValid_ ? oceanRenderCB_.foamRegionSize : regionSize};

		// 読み取り用と書き込み用を分け、更新後に役割を入れ替える。
		const uint32_t writeIndex = foamReadIndex_ ^ 1u;
		D3D12_RESOURCE_BARRIER barrier{};
		barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		barrier.Transition = {foamTextures_[writeIndex].Get(), D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
			kFoamReadState_, D3D12_RESOURCE_STATE_UNORDERED_ACCESS};
		commandList->ResourceBarrier(1, &barrier);

		// 泡更新の入力と出力をバインドして計算を実行する。
		ID3D12DescriptorHeap* heaps[] = {srvManager_->GetDescriptorHeap()};
		commandList->SetDescriptorHeaps(1, heaps);
		Service::Render::SetCSPSO(commandList, CSPipelineType::OceanFoam, useFFT ? L"FFTMain" : L"main");
		commandList->SetComputeRootConstantBufferView(0, transformBuffer_->GetBuffer()->GetGPUVirtualAddress());
		commandList->SetComputeRoot32BitConstants(1, sizeof(step) / sizeof(uint32_t), &step, 0);
		commandList->SetComputeRootDescriptorTable(2, srvManager_->GetGPUDescriptorHandle(foamDescriptorBase_ + foamReadIndex_));
		commandList->SetComputeRootDescriptorTable(3, srvManager_->GetGPUDescriptorHandle(foamDescriptorBase_ + 2 + writeIndex));
		if (useFFT) {
			commandList->SetComputeRootDescriptorTable(4, srvManager_->GetGPUDescriptorHandle(srvDisplaceIndex_));
			commandList->SetComputeRootDescriptorTable(5, srvManager_->GetGPUDescriptorHandle(srvRippleIndex_));
		}
		constexpr uint32_t groups = (kFoamResolution_ + kFoamThreads_ - 1) / kFoamThreads_;
		commandList->Dispatch(groups, groups, 1);

		// 更新した履歴を読み取り状態に戻し、描画用のパラメータに反映する。
		std::swap(barrier.Transition.StateBefore, barrier.Transition.StateAfter);
		commandList->ResourceBarrier(1, &barrier);
		foamReadIndex_ = writeIndex;
		foamHistoryValid_ = true;
		foamHistoryOrigin_ = origin;
		oceanRenderCB_.foamOrigin = origin;
		oceanRenderCB_.foamRegionSize = regionSize;
		oceanRenderCB_.foamHistoryEnabled = 1.0f;
		WriteOceanRenderCB();
	}

	///-------------------------------------------///
	/// カメラ行列と水面判定を更新し、描画用の定数バッファに反映する
	///-------------------------------------------///
	void FFTOceanBase::Update(const OceanParams& params) {
		// カメラの行列をシーン深度からの位置復元に使うため保存する。
		if (camera_) {
			oceanRenderCB_.inverseViewProjection = Math::Inverse4x4(camera_->GetViewProjectionMatrix());
			oceanRenderCB_.waterView = camera_->GetViewMatrix();
			oceanRenderCB_.viewProjection = camera_->GetViewProjectionMatrix();
		}

		// 海面の変換情報と水面判定を定数バッファへ反映する。
		WriteTransformCB(params);
		UpdateWaterline();
		WriteOceanRenderCB();
	}

	///-------------------------------------------///
	/// Gerstner 波と波のイベントを CPU とシェーダーで使う形式に変換する
	///-------------------------------------------///
	void FFTOceanBase::UpdateSurface(const GerstnerWaveSettings* waves, std::span<const OceanWaveEvent> events, float variation) {
		oceanRenderCB_.gerstnerActive = waves ? 1.0f : 0.0f;
		waveHeightBound_ = 0.0f;
		lateralDisplacement_ = 0.0f;

		// 常時波の設定をシェーダーと CPU のサンプリングで共有する。
		transformFrame_.surfaceVariation = variation;
		if (!waves) return;

		auto& transform = transformFrame_;
		constexpr float twoPi = 6.28318530718f;

		// 位相を曲げたときも、水平変位の勾配を逆算が収束する範囲に保つ。
		float steepnessBound = 0.0f;
		for (int i = 0; i < 3; ++i) {
			const auto& wave = waves[i];
			const float angle = wave.directionDegrees * (twoPi / 360.0f);
			const float k = twoPi / (std::max)(wave.wavelength, 1.0f);
			transform.gerstnerWaves[i] = {std::cos(angle), std::sin(angle), wave.amplitude, k};
			transform.gerstnerPhaseSpeeds[i] = k * wave.speed;
			transform.gerstnerPhases[i] = std::remainder(-transform.gerstnerPhaseSpeeds[i] * oceanRenderCB_.foamTime, twoPi);
			transform.gerstnerHorizontal[i] = wave.amplitude > 0.0f ? (std::max)(wave.steepness, 0.0f) / k : 0.0f;
			const float bendScale = (std::min)(kSwellWarpLength_ * k, kSwellMaxPhaseOffset_);
			steepnessBound += transform.gerstnerHorizontal[i] * (k + bendScale * kSwellBendSlopeBound_ * variation);

			// 水面判定の範囲に、ノイズで高くなった波頭も含める。
			waveHeightBound_ += std::abs(wave.amplitude) * (1.0f + kSwellHeightVariation_ * variation);
		}

		// 水平変位を制限し、波の変位の合計を水面判定用に記録する。
		const float steepnessScale = steepnessBound > 0.75f ? 0.75f / steepnessBound : 1.0f;
		for (int i = 0; i < 3; ++i) {
			transform.gerstnerHorizontal[i] = (std::min)((std::max)(waves[i].amplitude, 0.0f), transform.gerstnerHorizontal[i] * steepnessScale);
			lateralDisplacement_ += transform.gerstnerHorizontal[i];
		}

		// 波のイベントを寿命に応じて減衰させ、形状と伝播距離を格納する。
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

	///-------------------------------------------///
	/// カメラの水深とニアクリップ面が波面に触れる可能性を判定する
	///-------------------------------------------///
	void FFTOceanBase::UpdateWaterline() {
		auto& render = oceanRenderCB_;
		render.cameraWaterDepth = 0.0f;
		render.nearPlaneWaterline = 0.0f;
		if (!camera_ || render.gerstnerActive <= 0.5f) return;

		// カメラ位置を海面メッシュのローカル XZ 座標に変換する。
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

		// ニアクリップ面の四隅から、カメラ位置に対する高さと水平距離の上限を求める。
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

		// ニアクリップ面と波の横ずれを考慮して海面の範囲を判定する。
		const float worldMargin = (nearPlaneReach + lateralDisplacement_) / std::abs(determinant);
		const float marginX = worldMargin * std::hypot(world[2][2], world[2][0]);
		const float marginZ = worldMargin * std::hypot(world[0][0], world[0][2]);
		if (localX > 0.5f + marginX || localZ > 0.5f + marginZ) return;

		// 平均水面からの深さを求め、ニアクリップ面での水面判定の要否を設定する。
		const float meanDepth = render.waterSurfaceY - transform.cameraPos.y;
		render.cameraWaterDepth = localX <= 0.5f && localZ <= 0.5f ? meanDepth : 0.0f;
		const bool nearSurface = std::abs(meanDepth) <= waveHeightBound_ + nearPlaneVerticalSpan;
		const bool nearEdge = localX >= 0.5f - marginX || localZ >= 0.5f - marginZ;
		render.nearPlaneWaterline = (nearSurface || (meanDepth > 0.0f && nearEdge)) ? 1.0f : 0.0f;
	}

	///-------------------------------------------///
	/// 指定のワールド座標で海面の高さと水平流速を求める
	///-------------------------------------------///
	std::optional<OceanSurfaceSample> FFTOceanBase::SampleSurface(const Vector2& worldXZ) const {
		const auto& frame = transformFrame_;
		const bool gerstner = oceanRenderCB_.gerstnerActive > 0.5f;
		Vector2 origin = worldXZ;
		const auto phase = [&frame](int i, const Vector2& xz, float bend) {
			const auto& wave = frame.gerstnerWaves[i];
			const float bendScale = (std::min)(kSwellWarpLength_ * wave.w, kSwellMaxPhaseOffset_) * (i == 1 ? -1.0f : 1.0f);
			return wave.w * (wave.x * xz.x + wave.y * xz.y) + frame.gerstnerPhases[i] + bendScale * bend;
		};
		const float variation = frame.surfaceVariation;
		const auto bendNoise = [variation](const Vector2& xz) {
			return variation > 0.0f ? variation * SwellNoise(xz, 0.026f, 0.056f, 0.28f, 0xc76e1943u) : 0.0f;
		};

		// GerstnerSurface.hlsli と同じ逆算で、水平変位後の水面位置を求める。
		if (gerstner) {
			for (int iteration = 0; iteration < 16; ++iteration) {
				Vector2 offset{};
				const float bend = bendNoise(origin);
				for (int i = 0; i < 3; ++i) {
					const float displacement = frame.gerstnerHorizontal[i] * std::cos(phase(i, origin, bend));
					offset.x += frame.gerstnerWaves[i].x * displacement;
					offset.y += frame.gerstnerWaves[i].y * displacement;
				}
				const Vector2 next{worldXZ.x - offset.x, worldXZ.y - offset.y};
				const Vector2 delta{next.x - origin.x, next.y - origin.y};
				origin = next;
				if (delta.x * delta.x + delta.y * delta.y < 1e-8f) break;
			}
		}

		// 逆算した位置をローカル座標に変換し、海面メッシュの範囲内か確認する。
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

		// 逆算した座標で描画と同じ波高と位相を求め、浮力と水流に反映する。
		const float bend = bendNoise(origin);
		const float heightNoise = variation > 0.0f ? variation * SwellNoise(origin, 0.050f, 0.117f, 0.30f, 0x53a9b4c7u) : 0.0f;
		const float heightGain = 1.0f + kSwellHeightVariation_ * heightNoise;
		for (int i = 0; i < 3; ++i) {
			const auto& wave = frame.gerstnerWaves[i];
			const float crest = std::sin(phase(i, origin, bend));
			const float steepness = frame.gerstnerHorizontal[i] * wave.w;
			const float orbitalSpeed = frame.gerstnerHorizontal[i] * frame.gerstnerPhaseSpeeds[i];

			// 往復する水平速度に、波の進行方向への弱いストークスドリフトを加える。
			const float speed = orbitalSpeed * (crest + 0.5f * steepness);
			sample.height += wave.z * heightGain * crest;
			sample.horizontalVelocity.x += wave.x * speed;
			sample.horizontalVelocity.y += wave.y * speed;
		}

		// 伝播中の波のイベントによる水位と水平流速を加える。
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

	///-------------------------------------------///
	/// 海面を描画する前後のシーン色と深度を用途に応じてコピーする
	///-------------------------------------------///
	void FFTOceanBase::CaptureScene(ID3D12GraphicsCommandList* commandList, bool afterWater) {
		if (oceanRenderCB_.useShallowWater <= 0.5f && oceanRenderCB_.gerstnerActive <= 0.5f) {
			return;
		}

		// 描画のタイミングに応じて深度のコピー先を選ぶ。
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

		// シーンと保存先をコピー用の状態に切り替える。
		barriers[0] = transition(color, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
		barriers[1] = transition(depth, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_COPY_SOURCE);
		barriers[2] = transition(sceneColorCopy_.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
		barriers[3] = transition(depthCopy, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
		commandList->ResourceBarrier(_countof(barriers), barriers);

		// シーン色と深度を保存する。
		commandList->CopyResource(sceneColorCopy_.Get(), color);
		commandList->CopyResource(depthCopy, depth);

		// コピー元とコピー先の状態を描画・参照用に戻す。
		for (auto& barrier : barriers) {
			const auto before = barrier.Transition.StateBefore;
			barrier.Transition.StateBefore = barrier.Transition.StateAfter;
			barrier.Transition.StateAfter = before;
		}
		commandList->ResourceBarrier(_countof(barriers), barriers);
	}

	///-------------------------------------------///
	/// 海面描画に使う定数バッファとテクスチャをバインドする
	///-------------------------------------------///
	void FFTOceanBase::Bind(ID3D12GraphicsCommandList* commandList) {
		assert(commandList);
		assert(oceanBuffer_);
		assert(transformBuffer_);

		// SRVManagerからヒープを取得, 設定
		ID3D12DescriptorHeap* heaps[] = { srvManager_->GetDescriptorHeap() };
		commandList->SetDescriptorHeaps(1, heaps);

		// 頂点変換と海面の描画に使う定数バッファを設定する。
		commandList->SetGraphicsRootConstantBufferView(0, transformBuffer_->GetBuffer()->GetGPUVirtualAddress());
		commandList->SetGraphicsRootConstantBufferView(1, oceanBuffer_->GetBuffer()->GetGPUVirtualAddress());

		// FFT の変位・法線・泡と波紋のテクスチャを設定する。
		commandList->SetGraphicsRootDescriptorTable(2, srvManager_->GetGPUDescriptorHandle(srvDisplaceIndex_));
		commandList->SetGraphicsRootDescriptorTable(3, srvManager_->GetGPUDescriptorHandle(srvRippleIndex_));

		// 両方の描画方式で、計算シェーダーが更新した泡の履歴を使う。
		commandList->SetGraphicsRootDescriptorTable(4, srvManager_->GetGPUDescriptorHandle(foamDescriptorBase_ + foamReadIndex_));

		// 反射と屈折に使う環境マップとシーンのコピーを設定する。
		Service::Render::SetGraphicsRootDescriptorTable(commandList, 5, environmentMapName_);
		commandList->SetGraphicsRootDescriptorTable(6, srvManager_->GetGPUDescriptorHandle(sceneSrvIndex_));
	}

	///-------------------------------------------///
	/// 海面の描画パラメータへの参照を返す
	///-------------------------------------------///
	OceanRenderCB& FFTOceanBase::GetOceanRenderCB() { return oceanRenderCB_; }

	///-------------------------------------------///
	/// テクスチャのタイリング倍率を返す
	///-------------------------------------------///
	float FFTOceanBase::GetTileScale() const { return tileScale_; }

	///-------------------------------------------///
	/// 海面のサイズを返す
	///-------------------------------------------///
	float FFTOceanBase::GetSize() const { return size_; }

	///-------------------------------------------///
	/// 海面の描画と水面判定に使うカメラを設定する
	///-------------------------------------------///
	void FFTOceanBase::SetCamera(CameraCommon* camera) { camera_ = camera; }

	///-------------------------------------------///
	/// 海面の描画パラメータを設定する
	///-------------------------------------------///
	void FFTOceanBase::SetOceanRenderCB(const OceanRenderCB& data) { oceanRenderCB_ = data; }

	///-------------------------------------------///
	/// 海面のワールド行列を設定する
	///-------------------------------------------///
	void FFTOceanBase::SetWorldMatrix(const Matrix4x4& world) { worldMatrix_ = world; }

	///-------------------------------------------///
	/// テクスチャのタイリング倍率を設定する
	///-------------------------------------------///
	void FFTOceanBase::SetTileScale(float tileScale) { tileScale_ = tileScale; }

	///-------------------------------------------///
	/// 海面のサイズを設定する
	///-------------------------------------------///
	void FFTOceanBase::SetSize(float size) { size_ = size; }

	///-------------------------------------------///
	/// 変位マップの SRV インデックスを設定する
	///-------------------------------------------///
	void FFTOceanBase::SetDisplaceSRVIndex(uint32_t index) { srvDisplaceIndex_ = index; }

	///-------------------------------------------///
	/// 法線と泡のマップの SRV インデックスを設定する
	///-------------------------------------------///
	void FFTOceanBase::SetNormalFoamSRVIndex(uint32_t index) { srvNormalFoamIndex_ = index; }

	///-------------------------------------------///
	/// 波紋テクスチャの SRV インデックスを設定する
	///-------------------------------------------///
	void FFTOceanBase::SetRippleSRVIndex(uint32_t index) { srvRippleIndex_ = index; }

	///-------------------------------------------///
	/// 反射と屈折に使う環境マップの名前を設定する
	///-------------------------------------------///
	void FFTOceanBase::SetEnvironmentMapName(const std::string& name) { environmentMapName_ = name; }

	///-------------------------------------------///
	/// 海面の描画パラメータをマップ済みの定数バッファに書き込む
	///-------------------------------------------///
	void FFTOceanBase::WriteOceanRenderCB() {
		if (oceanRenderCBData_) {
			*oceanRenderCBData_ = oceanRenderCB_;
		}
	}

	///-------------------------------------------///
	/// 頂点変換と波の定数を更新し、定数バッファに書き込む
	///-------------------------------------------///
	void FFTOceanBase::WriteTransformCB(const OceanParams& params) {
		if (!transformCBData_ || !camera_) {
			return;
		}

		// ワールド行列とカメラの行列・位置を設定する。
		auto& frame = transformFrame_;
		frame.world = worldMatrix_;
		frame.view = camera_->GetViewMatrix();
		frame.projection = camera_->GetProjectionMatrix();
		const Matrix4x4& cameraWorld = camera_->GetWorldMatrix();
		frame.cameraPos = {cameraWorld.m[3][0], cameraWorld.m[3][1], cameraWorld.m[3][2]};

		// 海面の寸法、うねり、波紋の定数を反映する。
		frame.size = size_;
		frame.tileScale = tileScale_;
		frame.longWaveAmplitude = oceanRenderCB_.longWaveAmplitude;
		frame.longWaveCycles = oceanRenderCB_.longWaveCycles;
		frame.longWaveSpeed = oceanRenderCB_.longWaveSpeed;
		frame.time = oceanRenderCB_.foamTime;
		frame.spectrumGridWidth = params.gridWidth;
		frame.rippleFoamStrength = params.rippleFoamStrength;
		frame.rippleFoamThreshold = params.rippleFoamThreshold;
		const float windLength = std::hypot(params.windDirection.x, params.windDirection.y);
		const float drift = windLength > 1e-5f ? std::clamp(params.windowSpeed * 0.12f, 0.0f, 6.0f) / windLength : 0.0f;
		frame.fftFoamDrift = {params.windDirection.x * drift, params.windDirection.y * drift};
		*transformCBData_ = frame;
	}
}
