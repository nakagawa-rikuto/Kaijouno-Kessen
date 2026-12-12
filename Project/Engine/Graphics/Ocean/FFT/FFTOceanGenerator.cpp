///===Include===///
// 対応するヘッダー
#include "FFTOceanGenerator.h"
// 関連ヘッダー
#include "FFTOceanPreset.h"
// CameraCommon
#include "Engine/Camera/Base/CameraCommon.h"
// Service
#include "Service/DeltaTime.h"
#include "Service/GraphicsResourceGetter.h"
#include "Service/Render.h"
// C++
#include <cassert>
#include <algorithm>
#include <cmath>
#include <cstring>
// Math
#include "Math/MatrixMath.h"
#ifdef USE_IMGUI
// 外部ライブラリ・Windows SDK
#include <imgui.h>// ImGui
#endif // USE_IMGUI

namespace MiiEngine {
	///-------------------------------------------///
	/// Gerstner 波と FFT の描画方式を切り替える
	///-------------------------------------------///
	void FFTOceanGenerator::SetGerstnerEnabled(bool enabled) {
		if (useGerstner_ != enabled) {
			useGerstner_ = enabled;
			if (base_) {
				base_->ResetFoam();
				base_->ResetFFTSurfaceSamples();
			}
			waveEvents_.clear();
			ripplenInjections_.clear();
		}
	}

	///-------------------------------------------///
	/// 海面描画に使うカメラを設定する
	///-------------------------------------------///
	void FFTOceanGenerator::SetCamera(CameraCommon* camera) { base_->SetCamera(camera); }

	///-------------------------------------------///
	/// 海面メッシュの移動量を設定する
	///-------------------------------------------///
	void FFTOceanGenerator::SetTranslate(const Vector3& translate) { transform_.translate = translate; }

	///-------------------------------------------///
	/// 海面メッシュの回転を設定する
	///-------------------------------------------///
	void FFTOceanGenerator::SetRotate(const Quaternion& rotate) { transform_.rotate = rotate; }

	///-------------------------------------------///
	/// 海面メッシュの拡大率を設定する
	///-------------------------------------------///
	void FFTOceanGenerator::SetScale(const Vector3& scale) { transform_.scale = scale; }

	///-------------------------------------------///
	/// 海面の描画パラメータを設定する
	///-------------------------------------------///
	void FFTOceanGenerator::SetOceanRenderCB(const OceanRenderCB& data) { base_->SetOceanRenderCB(data); }

	///-------------------------------------------///
	/// FFT 計算パラメータを設定する
	///-------------------------------------------///
	void FFTOceanGenerator::SetOceanParams(const OceanParams& params) { compute_->SetOceanParams(params); }

	///-------------------------------------------///
	/// テクスチャのタイリング倍率を設定する
	///-------------------------------------------///
	void FFTOceanGenerator::SetTileScale(float tileScale) { base_->SetTileScale(tileScale); }

	///-------------------------------------------///
	/// 海面のサイズとメッシュの拡大率を設定する
	///-------------------------------------------///
	void FFTOceanGenerator::SetSize(float size) {
		base_->SetSize(size);
		transform_.scale = { size, 1.0f, size }; // サイズに合わせてスケールも更新
	}

	///-------------------------------------------///
	/// FFT 計算パラメータへの参照を返す
	///-------------------------------------------///
	OceanParams& FFTOceanGenerator::GetOceanParams() const { return compute_->GetOceanParams(); }

	///-------------------------------------------///
	/// 海面の描画パラメータへの参照を返す
	///-------------------------------------------///
	OceanRenderCB& FFTOceanGenerator::GetOceanRenderCB() const { return base_->GetOceanRenderCB(); }

	///-------------------------------------------///
	/// 頂点・インデックスバッファのマップを解除してリソースを解放する
	///-------------------------------------------///
	FFTOceanGenerator::~FFTOceanGenerator() {
		// Unmap
		if (vertex_ && vertex_->GetBuffer()) {
			vertex_->GetBuffer()->Unmap(0, nullptr);
		}
		if (index_ && index_->GetBuffer()) {
			index_->GetBuffer()->Unmap(0, nullptr);
		}
		vertex_.reset();
		index_.reset();
		base_.reset();
		compute_.reset();
		ripplenInjections_.clear();
	}

	///-------------------------------------------///
	/// 海面の描画と計算を初期化し、格子メッシュを作る
	///-------------------------------------------///
	void FFTOceanGenerator::Initialize(int gridSize) {
		ID3D12Device* device = Service::GraphicsResourceGetter::GetDXDevice();
		assert(device);

		gridSize_ = gridSize;

		// Countの設定
		vertexCount_ = (gridSize_ + 1) * (gridSize_ + 1);
		indexCount_ = gridSize_ * gridSize_ * 6;

		// 海面描画に使うバッファとビューを初期化する。
		base_ = std::make_unique<FFTOceanBase>();
		base_->Initialize(device);

		// FFT 計算と波紋シミュレーションのリソースを初期化する。
		compute_ = std::make_unique<FFTOceanCompute>();
		compute_->Initialize(device, gridSize_);

		// Compute側のSRVインデックスをBaseに渡す
		base_->SetDisplaceSRVIndex(compute_->GetSRVDisplaceIndex());
		base_->SetNormalFoamSRVIndex(compute_->GetSRVNormalFoamIndex());
		base_->SetRippleSRVIndex(compute_->GetRippleSimulator()->GetCurrentSRVIndex());

		base_->SetEnvironmentMapName("skyBox");

		// 海面メッシュの頂点と三角形のインデックスを生成する。
		CreateVertexBuffer(device);
		CreateIndexBuffer(device);

		// ワールド行列の初期化
		constexpr float kInitialTileScale = 1.0f;
		SetTileScale(kInitialTileScale);
	}

	///-------------------------------------------///
	/// 海面の行列、波の時刻、波のイベントをフレームごとに更新する
	///-------------------------------------------///
	void FFTOceanGenerator::Update() {
		float deltaTime = Service::DeltaTime::GetDeltaTime();

		// ワールド行列を更新してBaseに渡す
		UpdateWorldMatrix();
		base_->ReadFFTSurfaceSamples();

		// Compute側の時間更新
		compute_->Update(deltaTime);
		base_->GetOceanRenderCB().foamTime += deltaTime;

		// 泡は描画時に更新するため、前回の描画から経過した時間を蓄積する。
		foamDeltaTime_ += deltaTime;

		// 波のイベントの経過時間を進め、寿命を過ぎたものを取り除く。
		for (auto& event : waveEvents_) {
			event.age += deltaTime;
		}
		std::erase_if(waveEvents_, [](const OceanWaveEvent& event) { return event.age >= event.lifetime; });
		base_->UpdateSurface(useGerstner_ ? gerstnerWaves_ : nullptr, waveEvents_, surfaceVariation_);
	}

	///-------------------------------------------///
	/// 選択した波の方式で海面を描き、必要に応じて水中の画面効果を重ねる
	///-------------------------------------------///
	void FFTOceanGenerator::Draw(BlendMode mode) {
		// コマンドリストの取得
		ID3D12GraphicsCommandList* commandList = Service::GraphicsResourceGetter::GetDXCommandList();
		assert(commandList);

		// 物体の浮力と同じ波の状態に、このフレームの最終カメラ姿勢を反映する。
		if (!useFoamHistory_) base_->ResetFoam();
		base_->Update(compute_->GetOceanParams());

		// FFT の泡は、このフレームの変位・法線と波紋を使って発生させる。
		if (!useGerstner_) {
			FlushRipplenInjections(commandList);
			compute_->Dispatch(commandList);
			base_->SetRippleSRVIndex(compute_->GetRippleSimulator()->GetCurrentSRVIndex());
			base_->DispatchFFTSurfaceSamples(commandList);
		}
		if (useFoamHistory_) base_->UpdateFoam(commandList, foamDeltaTime_, foamHalfLife_);
		foamDeltaTime_ = 0.0f;

		// 屈折や反射で参照するシーンを海面描画の前に保存する。
		base_->CaptureScene(commandList);

		// パイプラインのセット
		Service::Render::SetPSO(commandList, useGerstner_ ? PipelineType::GerstnerOcean : PipelineType::FFTOcean,
			useGerstner_ ? BlendMode::kBlendModeNone : mode);

		// 頂点バッファ・インデックスバッファをセット
		commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
		commandList->IASetIndexBuffer(&indexBufferView_);
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		// CBV・テクスチャのバインド
		base_->Bind(commandList);

		// 描画
		commandList->DrawIndexedInstanced(indexCount_, 1, 0, 0, 0);

		if (useGerstner_) {
			// カメラの水深とニアクリップ面の位置に応じて水中効果を重ねる。
			const auto& render = base_->GetOceanRenderCB();
			if (render.cameraWaterDepth > 0.0f || render.nearPlaneWaterline > 0.5f) {
				base_->CaptureScene(commandList, true);
				Service::Render::SetPSO(commandList, PipelineType::UnderwaterOcean, BlendMode::kBlendModeNone);
				base_->Bind(commandList);
				commandList->DrawInstanced(3, 1, 0, 0);
			}
		} else {
			// 次回の FFT 計算で出力テクスチャに書き込める状態へ戻す。
			compute_->ResetResourceStatesForNextFrame(commandList);
		}
	}

	///-------------------------------------------///
	/// 波・描画・プリセットのデバッグ設定を表示する
	///-------------------------------------------///
	void FFTOceanGenerator::ShowImGui() {
#ifdef USE_IMGUI
		if (ImGui::Begin("Ocean")) {
			if (ImGui::RadioButton("FFT", !useGerstner_)) {
				SetGerstnerEnabled(false);
			}
			ImGui::SameLine();
			if (ImGui::RadioButton("Gerstner波", useGerstner_)) {
				SetGerstnerEnabled(true);
			}

			// どちらの方式でも、常時流れている波の高さと位相を調整する。
			ImGui::SliderFloat("常時の波のばらつき", &surfaceVariation_, 0.0f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
			if (ImGui::CollapsingHeader("泡の残り方")) {
				// 波頭を離れた泡の履歴を調整する。波頭に出る泡はシェーダーが別に計算する。
				ImGui::Checkbox("水面に泡を残す", &useFoamHistory_);
				ImGui::DragFloat("泡の半減期 (秒)", &foamHalfLife_, 0.05f, 0.2f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
				if (ImGui::Button("泡を消す")) base_->ResetFoam();
			}
			if (useGerstner_ && ImGui::CollapsingHeader("手動で波を発生", ImGuiTreeNodeFlags_DefaultOpen)) {
				ImGui::RadioButton("直進波", &manualWaveType_, 0);
				ImGui::SameLine();
				ImGui::RadioButton("円形波", &manualWaveType_, 1);
				if (manualWaveType_ == 0) {
					auto& wave = directionalWaveTest_;
					const float minimumSize = MinimumWaveSize();
					wave.width = (std::max)(wave.width, minimumSize);
					wave.length = (std::max)(wave.length, minimumSize);
					ImGui::DragFloat2("発生位置 (ワールド XZ)", &directionalWaveCenter_.x, 0.5f);
					ImGui::SliderFloat("進行方向 (0° = +X / 90° = +Z)", &wave.directionDegrees, -180.0f, 180.0f, "%.0f°");
					ImGui::DragFloat("横幅", &wave.width, 0.5f, minimumSize, (std::max)(240.0f, minimumSize + 1.0f), "%.1f", ImGuiSliderFlags_AlwaysClamp);
					ImGui::DragFloat("前後の長さ", &wave.length, 0.25f, minimumSize, (std::max)(80.0f, minimumSize + 1.0f), "%.1f", ImGuiSliderFlags_AlwaysClamp);
					ImGui::DragFloat("強さ (振幅)", &wave.amplitude, 0.025f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
					ImGui::DragFloat("速度 (単位/秒)", &wave.speed, 0.25f, 0.25f, 60.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
					ImGui::DragFloat("寿命 (秒)", &wave.lifetime, 0.1f, 0.1f, 15.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
					if (ImGui::Button("直進波を発生")) {
						EmitDirectionalWave({directionalWaveCenter_.x, 0.0f, directionalWaveCenter_.y}, wave);
					}
				} else {
					ImGui::DragFloat2("発生位置 (ワールド XZ)", &waveTestCenter_.x, 0.5f);
					ImGui::DragFloat("波長", &waveTestWavelength_, 0.25f, 1.0f, 80.0f);
					ImGui::DragFloat("振幅", &waveTestAmplitude_, 0.025f, 0.01f, 4.0f);
					ImGui::DragFloat("速度", &waveTestSpeed_, 0.25f, 0.25f, 60.0f);
					ImGui::DragFloat("寿命 (秒)", &waveTestLifetime_, 0.1f, 0.1f, 15.0f);
					if (ImGui::Button("円形波を発生")) {
						EmitWave({waveTestCenter_.x, 0.0f, waveTestCenter_.y}, waveTestWavelength_,
							waveTestAmplitude_, waveTestSpeed_, waveTestLifetime_);
					}
				}
			}
			if (useGerstner_ && ImGui::CollapsingHeader("Gerstner 波")) {
				for (int i = 0; i < 3; ++i) {
					ImGui::PushID(i);
					ImGui::Text("波 %d", i + 1);
					auto& wave = gerstnerWaves_[i];
					ImGui::SliderFloat("方向 (度)", &wave.directionDegrees, -180.0f, 180.0f);
					ImGui::DragFloat("高さ (振幅)", &wave.amplitude, 0.01f, 0.0f, 4.0f);
					ImGui::DragFloat("波長", &wave.wavelength, 0.2f, 2.0f, 140.0f);
					ImGui::DragFloat("進む速さ", &wave.speed, 0.1f, 0.0f, 25.0f);
					ImGui::SliderFloat("険しさ", &wave.steepness, 0.0f, 0.75f);
					ImGui::PopID();
				}
			}
			if (useGerstner_ && ImGui::CollapsingHeader("水中の設定")) {
				auto& render = base_->GetOceanRenderCB();
				ImGui::ColorEdit3("水中の色", &render.underwaterColor.x);
				ImGui::DragFloat("水中の視界距離", &render.underwaterVisibility, 0.25f, 1.0f, 200.0f);
				ImGui::DragFloat("水中にも適用するコースティクスの強さ", &render.causticsStrength, 0.01f, 0.0f, 2.0f);
			}

			// --- Transform ---
			if (ImGui::CollapsingHeader("Transform")) {
				ImGui::DragFloat3("Translate", &transform_.translate.x, 0.1f);
				float size = base_->GetSize();
				ImGui::DragFloat("Size", &size, 0.1f);
				SetSize(size);
			}

			// --- TransformCB（VS用）---
			if (!useGerstner_ && ImGui::CollapsingHeader("TransformCB")) {
				float tileScale = base_->GetTileScale();
				ImGui::DragFloat("タイルスケール", &tileScale, 0.1f, 0.1f, 10.0f);
				base_->SetTileScale(tileScale);
			}

			// --- OceanRenderCB（PS用）---
			if (ImGui::CollapsingHeader("色の設定")) {
				OceanRenderCB& r = base_->GetOceanRenderCB();
				ImGui::DragFloat3("光の方向", &r.sunDirection.x, 0.01f, -1.0f, 1.0f);
				ImGui::DragFloat("光の強さ", &r.sunPower, 0.1f, 0.0f, 5.0f);
				ImGui::ColorEdit3("光の色", &r.sunColor.x);
				ImGui::DragFloat("フレネルバイアス", &r.fresnelBias, 0.001f, 0.02f, 0.2f);
				ImGui::ColorEdit3("深海の色", &r.deepColor.x);
				ImGui::DragFloat("粗さ", &r.roughness, 0.01f, 0.0f, 1.0f);
				ImGui::ColorEdit3("浅瀬の色", &r.shallowColor.x);
				ImGui::DragFloat("SSSの強さ", &r.sssStrength, 0.01f, 0.0f, 3.0f);
				ImGui::ColorEdit3("泡の色", &r.foamColor.x);
				ImGui::DragFloat("泡の柔らかさ", &r.foamSoftness, 0.01f, 0.01f, 1.0f);
				ImGui::ColorEdit3("空の色（地平線）", &r.skyColorHorizon.x);
				ImGui::ColorEdit3("空の色（天頂）", &r.skyColorZenith.x);
				ImGui::DragFloat("泡ノイズの流れる速さ", &r.foamScrollSpeed, 0.01f, 0.0f, 5.0f);
				ImGui::DragFloat("屈折の強さ", &r.refractionStrength, 0.01f, 0.0f, 1.0f);
				bool useEnvironmentMap = r.useEnvironmentMap > 0.5f;
				if (ImGui::Checkbox("環境マップを使用", &useEnvironmentMap)) {r.useEnvironmentMap = useEnvironmentMap ? 1.0f : 0.0f;}
				ImGui::DragFloat("海面の不透明度", &r.OceanOpacity, 0.01f, 0.0f, 1.0f);
			}

			if (ImGui::CollapsingHeader("浅瀬の設定")) {
				OceanRenderCB& r = base_->GetOceanRenderCB();
				bool shallowWater = r.useShallowWater > 0.5f;
				if (ImGui::Checkbox("浅瀬を使用", &shallowWater)) {
					r.useShallowWater = shallowWater ? 1.0f : 0.0f;
				}
				ImGui::DragFloat("画面反射の強さ", &r.screenRefraction, 0.001f, 0.0f, 0.1f);
				ImGui::DragFloat("水の吸収", &r.waterAbsorption, 0.01f, 0.0f, 2.0f);
				ImGui::DragFloat("細かな波の法線強度", &r.detailNormalStrength, 0.01f, 0.0f, 0.5f);
				ImGui::DragFloat("コースティクスの強さ", &r.causticsStrength, 0.01f, 0.0f, 2.0f);
				ImGui::DragFloat("コースティクスの密度", &r.causticsScale, 0.01f, 0.05f, 4.0f);
				ImGui::DragFloat("コースティクスの速度", &r.causticsSpeed, 0.01f, 0.0f, 4.0f);
			}

			// --- OceanParams（CS用）---
			if (!useGerstner_ && ImGui::CollapsingHeader("波のパラメータ")) {
				OceanParams& p = compute_->GetOceanParams();
				float gridWidth = p.gridWidth;
				if (ImGui::DragFloat("グリッド幅", &gridWidth, 0.1f, 0.1f, 50000.0f)) {
					OceanParams updatedParams = p;
					updatedParams.gridWidth = gridWidth;
					compute_->SetOceanParams(updatedParams);
				}
				ImGui::DragFloat("風速", &p.windowSpeed, 0.1f, 0.0f, 100.0f);
				ImGui::DragFloat2("風向", &p.windDirection.x, 0.01f, -1.0f, 1.0f);
				ImGui::DragFloat("振幅", &p.amplitude, 0.0001f, 0.0001f, 50.0f);
				ImGui::DragFloat("波長", &p.lambda, 0.01f, 0.0f, 30.0f);
				ImGui::DragFloat("泡のしきい値", &p.foamThreshold, 0.01f, 0.0f, 1.0f);
				ImGui::DragFloat("波紋の泡の強さ", &p.rippleFoamStrength, 0.1f, 0.0f, 20.0f);
				ImGui::DragFloat("波紋の泡の曲率しきい値", &p.rippleFoamThreshold, 0.001f, 0.0f, 1.0f);
				OceanRenderCB& render = base_->GetOceanRenderCB();
				ImGui::DragFloat("うねりの高さ", &render.longWaveAmplitude, 0.01f, 0.0f, 1.0f);
				ImGui::DragFloat("うねりの周期数", &render.longWaveCycles, 1.0f, 1.0f, 128.0f);
				ImGui::DragFloat("うねりの速度", &render.longWaveSpeed, 0.01f, 0.0f, 3.0f);
			}

			// 波紋パラメータと発生テストの UI
			if (!useGerstner_ && ImGui::CollapsingHeader("波紋の設定")) {
				RippleSimulator* ripple = compute_->GetRippleSimulator();

				float waveSpeed = ripple->GetWaveSpeed();
				if (ImGui::DragFloat("伝播速度", &waveSpeed, 0.1f, 0.5f, 100.0f)) {
					ripple->SetWaveSpeed(waveSpeed);
				}

				float damping = ripple->GetDamping();
				if (ImGui::DragFloat("減衰係数", &damping, 0.001f, 0.900f, 0.999f)) {
					ripple->SetDamping(damping);
				}

				ImGui::DragFloat2("発生位置 (ワールド XZ)", &ripplePos_.x, 0.5f);

				// テスト用: 指定したワールド座標に波紋を発生させる。
				ImGui::Separator();
				ImGui::DragFloat("テスト半径", &rippleTestRadius_, 0.1f, 0.1f, 150.0f);
				ImGui::DragFloat("テスト強度", &rippleTestStrength_, 0.1f, 0.1f, 10.0f);
				if (ImGui::Button("波紋を発生")) {
					AddRipple({ripplePos_.x, 0.0f, ripplePos_.y}, rippleTestRadius_, rippleTestStrength_);
				}
			}

			// --- プリセット ---
			ImGui::Separator();
			ImGui::TextUnformatted("パラメーターのプリセット");
			const std::vector<std::string> availablePresets = FFTOceanPresetStore::List();
			if (ImGui::BeginCombo("保存済みプリセット", presetName_)) {
				for (const std::string& name : availablePresets) {
					const bool selected = name == presetName_;
					if (ImGui::Selectable(name.c_str(), selected)) {
						const size_t copyLength = (std::min)(name.size(), sizeof(presetName_) - 1);
						std::memcpy(presetName_, name.data(), copyLength);
						presetName_[copyLength] = '\0';
					}
					if (selected) ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}
			ImGui::InputText("プリセット名（英数字・_-）", presetName_, sizeof(presetName_));
			if (ImGui::Button("現在の設定をJSONに保存")) {
				SavePreset(presetName_);
			}
			ImGui::SameLine();
			if (ImGui::Button("JSONから一括適用")) {
				LoadPreset(presetName_);
			}
			if (!presetStatus_.empty()) {
				ImGui::TextWrapped("%s", presetStatus_.c_str());
			}
		}
		ImGui::End();
#endif // USE_IMGUI
	}

	///-------------------------------------------///
	/// 指定した位置に波紋を予約し、Gerstner 描画時は波のイベントに変換する
	///-------------------------------------------///
	void FFTOceanGenerator::AddRipple(const Vector3& worldPos, float radius, float strength) {
		if (useGerstner_) {
			constexpr float kWavelengthScale = 3.0f;
			constexpr float kWaveSpeed = 6.0f;
			constexpr float kWaveLifetime = 2.0f;
			EmitWave(worldPos, radius * kWavelengthScale, strength, kWaveSpeed, kWaveLifetime);
			return;
		}

		if (!std::isfinite(worldPos.x) || !std::isfinite(worldPos.z) ||
			!std::isfinite(radius) || !std::isfinite(strength) || radius <= 0.0f || strength <= 0.0f) return;

		// 変位前のメッシュと同じ XZ 軸でワールド座標を UV に変換する。
		const Matrix4x4 world = Math::MakeAffineQuaternionMatrix(transform_.scale, transform_.rotate, transform_.translate);
		const auto& m = world.m;
		const float determinant = m[0][0] * m[2][2] - m[0][2] * m[2][0];
		if (std::abs(determinant) < 1e-6f) return;
		const float x = worldPos.x - m[3][0];
		const float z = worldPos.z - m[3][2];
		const Vector2 uv{0.5f + (x * m[2][2] - z * m[2][0]) / determinant,
			0.5f + (z * m[0][0] - x * m[0][2]) / determinant};
		if (uv.x < 0.0f || uv.x > 1.0f || uv.y < 0.0f || uv.y > 1.0f) return;

		// 半径をメッシュの UV 単位に変換し、GPU に送る波紋を予約する。
		const float rippleRadius = radius / std::hypot(m[0][0], m[0][2]);
		ripplenInjections_.push_back({uv, rippleRadius, strength});
	}

	///-------------------------------------------///
	/// 指定した位置から広がる円形の波を登録する
	///-------------------------------------------///
	void FFTOceanGenerator::EmitWave(const Vector3& worldPos, float wavelength, float amplitude, float speed, float lifetime) {
		AddWaveEvent({{worldPos.x, worldPos.z}, wavelength, amplitude, speed, lifetime, 0.0f});
	}

	///-------------------------------------------///
	/// 指定した方向と幅を持つ波を登録する
	///-------------------------------------------///
	void FFTOceanGenerator::EmitDirectionalWave(const Vector3& worldPos, const DirectionalOceanWaveSettings& settings) {
		if (!std::isfinite(settings.directionDegrees) || !std::isfinite(settings.width) ||
			settings.width <= 0.0f || settings.amplitude <= 0.0f) {
			return;
		}

		// 角度を進行方向ベクトルに変換し、表示できる最小幅を確保する。
		constexpr float radiansPerDegree = 0.01745329252f;
		const float angle = std::remainder(settings.directionDegrees, 360.0f) * radiansPerDegree;
		AddWaveEvent({{worldPos.x, worldPos.z}, settings.length, settings.amplitude, settings.speed, settings.lifetime,
			0.0f, {std::cos(angle), std::sin(angle)}, (std::max)(settings.width, MinimumWaveSize())});
	}

	///-------------------------------------------///
	/// メッシュ上で表示できる波の最小寸法を求める
	///-------------------------------------------///
	float FFTOceanGenerator::MinimumWaveSize() const {
		// 波の形を表示できるようにグリッドの4区間を確保する。
		const float span = (std::max)(std::abs(transform_.scale.x), std::abs(transform_.scale.z));
		return (std::max)(0.01f, span * 4.0f / static_cast<float>(gridSize_));
	}

	///-------------------------------------------///
	/// 波のイベントを検証し、上限に達した場合は既存の波と入れ替える
	///-------------------------------------------///
	void FFTOceanGenerator::AddWaveEvent(OceanWaveEvent event) {
		if (!useGerstner_ || !std::isfinite(event.center.x) || !std::isfinite(event.center.y) ||
			!std::isfinite(event.length) || !std::isfinite(event.amplitude) || !std::isfinite(event.speed) || !std::isfinite(event.lifetime) ||
			event.length <= 0.0f || event.amplitude == 0.0f || event.speed <= 0.0f || event.lifetime <= 0.0f) {
			return;
		}

		// 波の長さをメッシュで表現できる範囲に収める。
		event.length = (std::max)(event.length, MinimumWaveSize());
		if (waveEvents_.size() == kMaxOceanWaveEvents) {
			// 足元の連続した小波で、まだ見えている大きな波を押し出さない。
			const auto weakest = std::ranges::min_element(waveEvents_, {}, [](const OceanWaveEvent& event) {
				return std::abs(event.amplitude) * (1.0f - event.age / event.lifetime);
			});
			if (std::abs(event.amplitude) <= std::abs(weakest->amplitude) * (1.0f - weakest->age / weakest->lifetime)) {
				return;
			}
			*weakest = event;
			return;
		}
		waveEvents_.push_back(event);
	}

	///-------------------------------------------///
	/// 指定のワールド座標で海面の高さと水平流速を取得する
	///-------------------------------------------///
	std::optional<OceanSurfaceSample> FFTOceanGenerator::SampleSurface(const Vector2& worldXZ) const {
		return base_->SampleSurface(worldXZ);
	}

	///-------------------------------------------///
	/// XZ 平面上の格子の頂点を作り、頂点バッファに格納する
	///-------------------------------------------///
	void FFTOceanGenerator::CreateVertexBuffer(ID3D12Device* device) {
		vertex_ = std::make_unique<BufferBase>();
		vertex_->Create(device, sizeof(OceanGridVertex) * vertexCount_);

		// マッピング
		void* mapped = nullptr;
		vertex_->GetBuffer()->Map(0, nullptr, &mapped);
		vertexData_ = static_cast<OceanGridVertex*>(mapped);

		// グリッド頂点データを生成（XZ 平面上、Y=0）
		// UV は [0, 1] で正規化、後で VS 側で TileScale を掛ける
		for (int z = 0; z <= gridSize_; ++z) {
			for (int x = 0; x <= gridSize_; ++x) {
				int index = z * (gridSize_ + 1) + x;
				float fx = static_cast<float>(x) / static_cast<float>(gridSize_);
				float fz = static_cast<float>(z) / static_cast<float>(gridSize_);

				// Position: XZ 平面上に [-0.5, 0.5] の範囲で配置
				vertexData_[index].position = { fx - 0.5f, 0.0f, fz - 0.5f };

				// TexCoord: [0, 1] で正規化
				vertexData_[index].texCoord = { fx, fz };
			}
		}

		// VertexBufferView の設定
		vertexBufferView_.BufferLocation = vertex_->GetBuffer()->GetGPUVirtualAddress();
		vertexBufferView_.SizeInBytes = sizeof(OceanGridVertex) * vertexCount_;
		vertexBufferView_.StrideInBytes = sizeof(OceanGridVertex);
	}

	///-------------------------------------------///
	/// 格子の各マスを２つの三角形に分け、インデックスを格納する
	///-------------------------------------------///
	void FFTOceanGenerator::CreateIndexBuffer(ID3D12Device* device) {
		index_ = std::make_unique<BufferBase>();
		index_->Create(device, sizeof(uint32_t) * indexCount_);

		// マッピング
		void* mapped = nullptr;
		index_->GetBuffer()->Map(0, nullptr, &mapped);
		indexData_ = static_cast<uint32_t*>(mapped);

		// インデックスデータを生成
		uint32_t idx = 0;
		for (int z = 0; z < gridSize_; ++z) {
			for (int x = 0; x < gridSize_; ++x) {
				uint32_t topLeft = z * (gridSize_ + 1) + x;
				uint32_t topRight = z * (gridSize_ + 1) + x + 1;
				uint32_t bottomLeft = (z + 1) * (gridSize_ + 1) + x;
				uint32_t bottomRight = (z + 1) * (gridSize_ + 1) + x + 1;

				// 三角形1: topLeft → bottomLeft → topRight
				indexData_[idx++] = topLeft;
				indexData_[idx++] = bottomLeft;
				indexData_[idx++] = topRight;

				// 三角形2: topRight → bottomLeft → bottomRight
				indexData_[idx++] = topRight;
				indexData_[idx++] = bottomLeft;
				indexData_[idx++] = bottomRight;
			}
		}

		// IndexBufferView の設定
		indexBufferView_.BufferLocation = index_->GetBuffer()->GetGPUVirtualAddress();
		indexBufferView_.SizeInBytes = sizeof(uint32_t) * indexCount_;
		indexBufferView_.Format = DXGI_FORMAT_R32_UINT;
	}

	///-------------------------------------------///
	/// 拡大・回転・移動を合成して海面のワールド行列を更新する
	///-------------------------------------------///
	void FFTOceanGenerator::UpdateWorldMatrix() {
		// Scale → Rotate → Translate のSRT行列を合成
		Matrix4x4 worldMatrix = Math::MakeAffineQuaternionMatrix(transform_.scale, transform_.rotate, transform_.translate);
		base_->SetWorldMatrix(worldMatrix);
	}

	///-------------------------------------------///
	/// 予約した波紋を GPU に送信してキューを空にする
	///-------------------------------------------///
	void FFTOceanGenerator::FlushRipplenInjections(ID3D12GraphicsCommandList* commandList) {
		if (ripplenInjections_.empty()) {
			return;
		}

		// 参照
		RippleSimulator* ripple = compute_->GetRippleSimulator();

		// 波紋の追加
		ripple->AddRipples(commandList, ripplenInjections_);

		// 波紋をGPUに送った後はクリア
		ripplenInjections_.clear();
	}

	///-------------------------------------------///
	/// 現在の海面設定から保存対象の値を取り出す
	///-------------------------------------------///
	FFTOceanPreset FFTOceanGenerator::CapturePreset() const {
		FFTOceanPreset preset{};

		// 海面の変換と FFT 計算・描画の設定を保存用データに写す。
		preset.translate = transform_.translate;
		preset.rotate = transform_.rotate;
		preset.scale = transform_.scale;
		preset.size = base_->GetSize();
		preset.tileScale = base_->GetTileScale();
		preset.oceanParams = compute_->GetOceanParams();
		preset.render = base_->GetOceanRenderCB();

		// 波紋の設定とテスト用の入力値を保存用データに写す。
		const RippleSimulator* ripple = compute_->GetRippleSimulator();
		preset.rippleWaveSpeed = ripple->GetWaveSpeed();
		preset.rippleDamping = ripple->GetDamping();
		preset.rippleInjectionUV = ripplePos_; // 既存の JSON キーを維持し、ワールド XZ を保存する。
		preset.rippleTestRadius = rippleTestRadius_;
		preset.rippleTestStrength = rippleTestStrength_;
		return preset;
	}

	///-------------------------------------------///
	/// プリセットの波・描画・メッシュ・波紋の設定を適用する
	///-------------------------------------------///
	void FFTOceanGenerator::ApplyPreset(const FFTOceanPreset& preset) {
		// 実行中に更新される値は現在の値を維持し、プリセット対象だけを置き換える。
		OceanParams ocean = compute_->GetOceanParams();
		ocean.gridWidth = preset.oceanParams.gridWidth;
		ocean.windowSpeed = preset.oceanParams.windowSpeed;
		ocean.windDirection = preset.oceanParams.windDirection;
		ocean.amplitude = preset.oceanParams.amplitude;
		ocean.lambda = preset.oceanParams.lambda;
		ocean.foamThreshold = preset.oceanParams.foamThreshold;
		ocean.rippleFoamStrength = preset.oceanParams.rippleFoamStrength;
		ocean.rippleFoamThreshold = preset.oceanParams.rippleFoamThreshold;

		// 描画設定からプリセットに含まれる項目を更新する。
		OceanRenderCB render = base_->GetOceanRenderCB();
		const OceanRenderCB& source = preset.render;
		render.sunDirection = source.sunDirection;
		render.sunPower = source.sunPower;
		render.sunColor = source.sunColor;
		render.fresnelBias = source.fresnelBias;
		render.deepColor = source.deepColor;
		render.roughness = source.roughness;
		render.shallowColor = source.shallowColor;
		render.sssStrength = source.sssStrength;
		render.foamColor = source.foamColor;
		render.foamSoftness = source.foamSoftness;
		render.skyColorHorizon = source.skyColorHorizon;
		render.useEnvironmentMap = source.useEnvironmentMap;
		render.skyColorZenith = source.skyColorZenith;
		render.OceanOpacity = source.OceanOpacity;
		render.foamScrollSpeed = source.foamScrollSpeed;
		render.refractionStrength = source.refractionStrength;
		render.longWaveAmplitude = source.longWaveAmplitude;
		render.longWaveCycles = source.longWaveCycles;
		render.longWaveSpeed = source.longWaveSpeed;
		render.useShallowWater = source.useShallowWater;
		render.screenRefraction = source.screenRefraction;
		render.waterAbsorption = source.waterAbsorption;
		render.causticsStrength = source.causticsStrength;
		render.causticsScale = source.causticsScale;
		render.causticsSpeed = source.causticsSpeed;
		render.detailNormalStrength = source.detailNormalStrength;

		// 更新した海面パラメータとメッシュの変換を適用する。
		SetOceanParams(ocean);
		SetOceanRenderCB(render);
		SetTranslate(preset.translate);
		SetRotate(preset.rotate);
		SetSize(preset.size);
		SetScale(preset.scale);
		SetTileScale(preset.tileScale);

		// 波紋の伝播・減衰とテスト用の入力値を反映する。
		RippleSimulator* ripple = compute_->GetRippleSimulator();
		ripple->SetWaveSpeed(preset.rippleWaveSpeed);
		ripple->SetDamping(preset.rippleDamping);
		ripplePos_ = preset.rippleInjectionUV;
		rippleTestRadius_ = preset.rippleTestRadius;
		rippleTestStrength_ = preset.rippleTestStrength;
	}

	///-------------------------------------------///
	/// 現在の海面設定を指定名の JSON プリセットに保存する
	///-------------------------------------------///
	bool FFTOceanGenerator::SavePreset(const std::string& name) {
		return FFTOceanPresetStore::Save(name, CapturePreset(), presetStatus_);
	}

	///-------------------------------------------///
	/// 指定名の JSON プリセットを読み込み、海面に適用する
	///-------------------------------------------///
	bool FFTOceanGenerator::LoadPreset(const std::string& name) {
		FFTOceanPreset preset{};
		if (!FFTOceanPresetStore::Load(name, preset, presetStatus_)) return false;
		ApplyPreset(preset);
		return true;
	}

	///-------------------------------------------///
	/// 指定名のプリセットがある場合に読み込んで適用する
	///-------------------------------------------///
	bool FFTOceanGenerator::LoadPresetIfExists(const std::string& name) {
		if (!FFTOceanPresetStore::Exists(name)) return false;
		return LoadPreset(name);
	}}
