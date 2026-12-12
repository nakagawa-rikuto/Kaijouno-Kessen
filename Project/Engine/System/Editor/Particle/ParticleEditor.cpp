///===Include===///
// 対応するヘッダー
#include "ParticleEditor.h"
#ifdef USE_IMGUI
// エンジン
#include "Engine/Graphics/Particle/ParticleGroup.h"
#include "Engine/System/Managers/ModelManager.h"
#include "Engine/System/Editor/TexturePicker.h"
// サービス
#include "Service/DeltaTime.h"
#include "Service/Locator.h"
// 外部ライブラリ・Windows SDK
#include <imgui.h>
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string_view>
// 外部ライブラリ・Windows SDK
#include <windows.h>

namespace MiiEngine {
	namespace {
		using Module = ParticleUpdateModule;

		///-------------------------------------------///
		/// ファイルパスを ImGui に表示できる UTF-8 文字列へ変換する
		///-------------------------------------------///
		std::string Utf8(const std::filesystem::path& path) {
			const auto text = path.u8string();
			return std::string(text.begin(), text.end());
		}

		///-------------------------------------------///
		/// UTF-8 の入力文字列をファイルシステムのパスに変換する
		///-------------------------------------------///
		std::filesystem::path Utf8Path(std::string_view text) {
			return std::filesystem::path(std::u8string(text.begin(), text.end()));
		}

		///-------------------------------------------///
		/// 文字列の編集欄を表示し、変更を受け取った値へ反映する
		///-------------------------------------------///
		bool EditText(const char* label, std::string& value) {
			char buffer[256]{};
			std::snprintf(buffer, sizeof(buffer), "%s", value.c_str());
			if (!ImGui::InputText(label, buffer, sizeof(buffer))) return false;
			value = buffer;
			return true;
		}

		///-------------------------------------------///
		/// アセットの候補をコンボに表示し、選択された名前を保存する
		///-------------------------------------------///
		bool SelectAsset(const char* label, std::string& value, const auto& choices) {
			// アセット切り替え時に編集中の内容を確認する。
			bool changed = false;
			if (ImGui::BeginCombo(label, value.empty() ? "モデル既定" : value.c_str())) {
				for (const char* choice : choices) {
					if (ImGui::Selectable(*choice ? choice : "モデル既定", value == choice)) {
						value = choice;
						changed = true;
					}
				}
				ImGui::EndCombo();
			}
			return changed;
		}

		///-------------------------------------------///
		/// モデル既定と個別テクスチャの候補を表示し、選択とプレビューを扱う
		///-------------------------------------------///
		bool SelectTexture(const std::string& modelName, std::string& selected) {
			// 組み込みテクスチャを選択候補として用意する。
			constexpr const char* choices[]{ "", "White", "Particle", "circle", "circle2", "Solar", "Corona",
				"Cloud", "Smoke", "gradationLine", "Spark", "Fire", "Flame", "FlameEye", "MovementBoundary" };
			auto& textures = *Service::Locator::GetTextureManager();
			const auto defaultKey = Service::Locator::GetModelManager()->GetDefaultTextureKey(modelName);
			bool changed = false;
			if (ImGui::BeginCombo("テクスチャ", selected.empty() ? "モデル既定" : selected.c_str(), ImGuiComboFlags_HeightLargest)) {
				for (const char* choice : choices) {
					const bool useDefault = *choice == '\0';
					const bool active = selected == choice;
					ImGui::PushID(choice);
					if (Editor::TextureChoice(textures, useDefault ? defaultKey : std::string(choice),
						useDefault ? "モデル既定" : choice, active)) {
						selected = choice;
						changed = true;
					}
					ImGui::PopID();
				}
				ImGui::EndCombo();
			}

			const auto& key = selected.empty() ? defaultKey : selected;
			if (!Editor::DrawSelectedTexture(textures, key)) {
				ImGui::TextDisabled("%s", key.empty() ? "テクスチャなし" : "テクスチャをプレビューできません");
			}
			return changed;
		}

		///-------------------------------------------///
		/// 時刻と値を表示範囲に変換し、成分ごとのキーフレームカーブを描く
		///-------------------------------------------///
		void DrawCurve(const std::vector<ParticleCurveKey>& keys, bool color) {
			// カーブを描画する領域を確保する。
			const ImVec2 origin = ImGui::GetCursorScreenPos();
			const ImVec2 size{ (std::max)(ImGui::GetContentRegionAvail().x, 1.0f), 64.0f };
			auto* draw = ImGui::GetWindowDrawList();
			draw->AddRectFilled(origin, { origin.x + size.x, origin.y + size.y }, ImGui::GetColorU32(ImGuiCol_FrameBg));
			constexpr ImU32 colors[]{ IM_COL32(255, 115, 106, 255), IM_COL32(131, 230, 156, 255),
				IM_COL32(111, 186, 255, 255), IM_COL32(245, 245, 245, 255) };
			for (int channel = 0; channel < (color ? 4 : 3); ++channel) {
				const auto value = [channel](const Vector4& v) {
					const float components[]{ v.x, v.y, v.z, v.w };
					return components[channel];
				};
				float lower = 0.0f;
				float upper = 1.0f;
				for (const auto& key : keys) {
					lower = (std::min)(lower, value(key.value));
					upper = (std::max)(upper, value(key.value));
				}
				const auto point = [&](float time, const Vector4& v) {
					return ImVec2{ origin.x + size.x * time,
						origin.y + size.y * (1.0f - (value(v) - lower) / (upper - lower)) };
				};
				auto previous = point(0.0f, keys.front().value);
				for (const auto& key : keys) {
					const auto next = point(key.time, key.value);
					draw->AddLine(previous, next, colors[channel], 1.5f);
					draw->AddCircleFilled(next, 2.5f, colors[channel]);
					previous = next;
				}
				draw->AddLine(previous, point(1.0f, keys.back().value), colors[channel], 1.5f);
			}
			ImGui::Dummy(size);
		}

		///-------------------------------------------///
		/// キーの値と時刻を編集し、キーの追加・削除を処理する
		///-------------------------------------------///
		bool EditCurve(std::vector<ParticleCurveKey>& keys, bool color) {
			DrawCurve(keys, color);
			bool changed = false;
			ImGui::TextUnformatted("時刻は寿命の 0〜1");

			// 隣接キーの間に時刻を収め、キーごとの値の編集と削除を扱う。
			for (size_t index = 0; index < keys.size(); ++index) {
				auto& key = keys[index];
				ImGui::PushID(static_cast<int>(index));
				const float lower = index == 0 ? 0.0f : keys[index - 1].time + 0.001f;
				const float upper = index + 1 == keys.size() ? 1.0f : keys[index + 1].time - 0.001f;
				ImGui::BeginDisabled(lower >= upper);
				if (ImGui::DragFloat("時刻", &key.time, 0.005f, lower, upper, "%.3f", ImGuiSliderFlags_AlwaysClamp)) {
					key.time = std::clamp(key.time, lower, upper);
					changed = true;
				}
				ImGui::EndDisabled();
				if (color) {
					changed |= ImGui::ColorEdit4("色", &key.value.x, ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR);
				} else {
					changed |= ImGui::DragFloat3("XYZ", &key.value.x, 0.02f, 0.0f, 1000.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
				}
				ImGui::BeginDisabled(keys.size() == 1);
				const bool remove = ImGui::SmallButton("キーを削除");
				ImGui::EndDisabled();
				ImGui::PopID();
				if (remove) {
					keys.erase(keys.begin() + static_cast<std::ptrdiff_t>(index));
					return true;
				}
			}

			ImGui::BeginDisabled(keys.size() == ParticleUpdateProgram::kMaxKeys);
			if (ImGui::Button("キーを追加")) {
				// 最大の間隔に線形補間したキーを挿入する。
				size_t slot = 0;
				float gap = keys.front().time;
				for (size_t index = 1; index < keys.size(); ++index) {
					const float distance = keys[index].time - keys[index - 1].time;
					if (distance > gap) {
						gap = distance;
						slot = index;
					}
				}
				if (1.0f - keys.back().time > gap) slot = keys.size();
				const float before = slot == 0 ? 0.0f : keys[slot - 1].time;
				const float after = slot == keys.size() ? 1.0f : keys[slot].time;
				const auto first = keys[slot == 0 ? 0 : slot - 1].value;
				const auto last = keys[(std::min)(slot, keys.size() - 1)].value;
				keys.insert(keys.begin() + static_cast<std::ptrdiff_t>(slot),
					{ (before + after) * 0.5f, (first + last) * 0.5f });
				changed = true;
			}
			ImGui::EndDisabled();
			return changed;
		}

		///-------------------------------------------///
		/// 指定の更新モジュールに対応するパラメータの編集欄を表示する
		///-------------------------------------------///
		bool EditUpdateModule(Module module, ParticleEmitterDefinition& emitter) {
			// 選択した更新モジュールに対応する項目を編集する。
			auto& settings = emitter.settings;
			auto& motion = settings.advanced.motion;
			switch (module) {
			case Module::Gravity:
				return ImGui::DragFloat("Y 加速度", &settings.physics.gravity, 0.1f);
			case Module::Acceleration:
				return ImGui::DragFloat3("加速度 XYZ", &settings.physics.acceleration.x, 0.1f);
			case Module::Integrate:
				ImGui::TextUnformatted("現在の速度で位置を進めます。");
				return false;
			case Module::Rotation: {
				bool changed = ImGui::Checkbox("回転速度をランダム化", &settings.rotation.randomRotation);
				changed |= ImGui::DragFloat3("回転速度（最小）", &settings.rotation.rotationSpeedMin.x, 0.05f);
				if (settings.rotation.randomRotation) {
					changed |= ImGui::DragFloat3("回転速度（最大）", &settings.rotation.rotationSpeedMax.x, 0.05f);
				}
				return changed;
			}

			case Module::ColorCurve: return EditCurve(emitter.colorKeys, true);

			case Module::ScaleCurve: return EditCurve(emitter.scaleKeys, false);
			case Module::Follow:
				return ImGui::SliderFloat("追従率", &motion.followStrength, 0.0f, 1.0f);
			case Module::Damping:
				return ImGui::SliderFloat("速度の残存率 / フレーム", &motion.velocityDamping, 0.0f, 1.0f);
			case Module::Swirl: {
				bool changed = ImGui::DragFloat("角速度", &motion.swirlingSpeed, 0.05f);
				changed |= ImGui::DragFloat("拡散速度", &motion.expansionRate, 0.05f);
				return changed;
			}
			case Module::RotationInfluence:
				return ImGui::DragFloat("回転の影響", &motion.rotationInfluence, 0.05f);
			case Module::BillboardSpin:
				return ImGui::DragFloat("Z 回転速度", &motion.billboardRotationSpeed, 0.05f);
			default: return false;
			}
		}
	}

	///-------------------------------------------///
	/// エディターを初期化前の状態にする
	///-------------------------------------------///
	ParticleEditor::ParticleEditor() = default;

	///-------------------------------------------///
	/// プレビューとエディターの編集データを解放する
	///-------------------------------------------///
	ParticleEditor::~ParticleEditor() = default;

	///-------------------------------------------///
	/// エディターの表示状態を設定する
	///-------------------------------------------///
	void ParticleEditor::SetVisible(bool visible) { visible_ = visible; }

	///-------------------------------------------///
	/// 操作結果のメッセージとエラーの有無を記録する
	///-------------------------------------------///
	void ParticleEditor::SetStatus(std::string text, bool error) {
		status_ = std::move(text);
		error_ = error;
	}

	///-------------------------------------------///
	/// エディターが表示されているかを返す
	///-------------------------------------------///
	bool ParticleEditor::IsVisible() const { return visible_; }

	///-------------------------------------------///
	/// 初期エフェクトと編集履歴を用意する
	///-------------------------------------------///
	void ParticleEditor::Initialize() {
		NewEffect();
		SetStatus({});
	}

	///-------------------------------------------///
	/// エディターの表示状態を反転する
	///-------------------------------------------///
	void ParticleEditor::ToggleVisibility() { visible_ = !visible_; }

	///-------------------------------------------///
	/// プレビューの時間と発生位置を更新し、条件を満たす場合はループ再生する
	///-------------------------------------------///
	void ParticleEditor::Update() {
		if (!visible_ || !preview_ || paused_) return;

		// プレビュー時間を進め、移動プレビューの場合は発生位置を揺らす。
		previewTime_ += Service::DeltaTime::GetDeltaTime();
		auto position = previewPosition_;
		if (movingPreview_) position.x += 4.0f * std::sin(previewTime_ * 2.0f);
		preview_->SetEmitterPosition(position);
		preview_->Update();

		// 発生できるエミッターがあり、ループが有効なら終了後に作り直す。
		const auto& source = compareOriginal_ && original_ ? *original_ : effect_;
		if (preview_->IsFinish() && loop_ &&
			std::ranges::any_of(source.emitters, [](const auto& emitter) {
				return emitter.enabled && (!emitter.settings.emission.isBurst || emitter.settings.emission.burstCount > 0);
			})) {
			RestartPreview();
		}
	}

	///-------------------------------------------///
	/// 表示中のエディターでプレビュー用の粒子を描画する
	///-------------------------------------------///
	void ParticleEditor::DrawPreview() {
		if (visible_ && preview_) preview_->Draw();
	}

	///-------------------------------------------///
	/// 現在選択している定義から、プレビュー用のグループを作り直す
	///-------------------------------------------///
	void ParticleEditor::RestartPreview() {
		const auto& source = compareOriginal_ && original_ ? *original_ : effect_;
		previewTime_ = 0.0f;

		// 固定シードでプレビュー用の粒子グループを作り直す。
		try {
			auto preview = std::make_unique<ParticleGroup>();
			preview->Initialize(previewPosition_, source, 42u);
			preview_ = std::move(preview);
		} catch (const std::exception& e) {
			preview_.reset();
			SetStatus(e.what(), true);
		}
	}

	///-------------------------------------------///
	/// 編集履歴を消し、現在の定義を履歴の起点として記録する
	///-------------------------------------------///
	void ParticleEditor::ResetHistory() {
		history_.ClearHistory();
		history_.PushState(effect_);
		pendingEdit_ = false;
		selectedEmitter_ = 0;
	}

	///-------------------------------------------///
	/// 新規エフェクトの既定値を設定し、選択と履歴を初期化する
	///-------------------------------------------///
	void ParticleEditor::NewEffect() {
		effect_ = {};
		original_.reset();
		openedPath_.clear();
		compareOriginal_ = false;
		std::snprintf(saveName_.data(), saveName_.size(), "%s.json", effect_.name.c_str());
		ResetHistory();
		if (preview_) RestartPreview();
		SetStatus({});
	}

	///-------------------------------------------///
	/// 保存フォルダーから JSON ファイルを列挙して名前順に並べる
	///-------------------------------------------///
	void ParticleEditor::RefreshFiles() {
		// 保存先からパーティクル定義ファイルを探す。
		files_.clear();
		std::error_code error;
		for (std::filesystem::directory_iterator entry(kSaveDirectory, error), end;
			entry != end && !error; entry.increment(error)) {
			if (entry->is_regular_file(error) &&
				(entry->path().extension() == ".json" || entry->path().filename() == ".json")) {
				files_.push_back(entry->path());
			}
		}
		std::ranges::sort(files_);
		if (error) SetStatus("保存フォルダーを読み込めません。", true);
	}

	///-------------------------------------------///
	/// JSON からエフェクトを読み込み、旧形式の取り込みと編集状態の初期化を行う
	///-------------------------------------------///
	void ParticleEditor::Load(const std::filesystem::path& path) {
		try {
			// JSON を開いて定義を読み込む。
			std::ifstream file(path);
			if (!file) throw std::runtime_error("JSON を開けません。");
			auto effect = ParticleEffectDefinition::FromJson(nlohmann::json::parse(file));
			original_.reset();
			openedPath_ = path;
			auto name = Utf8(path.filename());

			// 旧形式は比較用に保存し、編集側に新しい名前と保存先候補を設定する。
			const bool imported = effect.legacy;
			if (imported) {
				original_ = effect;
				effect.legacy = false;
				effect.name += "_system";
				openedPath_.clear();
				name = (path.filename() == ".json" ? original_->name : Utf8(path.stem())) + "_system.json";
			}

			// 読み込んだ定義を適用し、履歴とプレビューを作り直す。
			effect_ = std::move(effect);
			compareOriginal_ = false;
			std::snprintf(saveName_.data(), saveName_.size(), "%s", name.c_str());
			ResetHistory();
			SetStatus(imported ? "旧形式を取り込みました。別名で保存できます。" : "エフェクトを開きました。");
			RestartPreview();
		} catch (const std::exception& e) {
			SetStatus(e.what(), true);
		}
	}

	///-------------------------------------------///
	/// 定義を検証し、一時ファイルを経由して JSON を保存する
	///-------------------------------------------///
	void ParticleEditor::Save(bool overwrite) {
		try {
			// 保存するエフェクト名とファイル名を確認する。
			std::string filename = saveName_.data();
			if (effect_.name.empty()) throw std::invalid_argument("エフェクト名を入力してください。");
			if (original_ && effect_.name == original_->name) {
				throw std::invalid_argument("Game で区別できるよう、旧版と異なるエフェクト名を入力してください。");
			}
			if (filename.empty() || filename == "." || filename == ".." || filename.front() == ' ' ||
				filename.back() == ' ' || filename.back() == '.' || filename.find_first_of("\\/:*?\x22<>|") != std::string::npos) {
				throw std::invalid_argument("保存フォルダー内のファイル名を入力してください。");
			}
			if (!filename.ends_with(".json")) filename += ".json";
			const auto path = std::filesystem::path(kSaveDirectory) / Utf8Path(filename);

			// 同名ファイルの形式を確かめ、必要な場合は上書き確認を表示する。
			if (std::filesystem::exists(path)) {
				std::ifstream existing(path);
				if (!existing || ParticleEffectDefinition::FromJson(nlohmann::json::parse(existing)).legacy) {
					throw std::invalid_argument("旧形式のファイルには別のファイル名を使用してください。");
				}
				if (!overwrite && path != openedPath_) {
					ImGui::OpenPopup("同名ファイルを置き換えますか？");
					return;
				}
			}

			// JSON の内容を検証し、競合しない一時ファイル名を決める。
			const auto json = effect_.ToJson();
			ParticleEffectDefinition::FromJson(json);
			std::filesystem::create_directories(kSaveDirectory);
			auto temporary = path;
			temporary += L".tmp";
			for (unsigned index = 1; std::filesystem::exists(temporary); ++index) {
				temporary = path;
				temporary += L".tmp" + std::to_wstring(index);
			}
			try {
				// 一時ファイルへの書き込みを完了してから保存先へ移動する。
				std::ofstream file(temporary, std::ios::binary);
				file.exceptions(std::ios::badbit | std::ios::failbit);
				file << json.dump(2) << '\n';
				file.close();
				const DWORD flags = MOVEFILE_WRITE_THROUGH |
					(overwrite || path == openedPath_ ? MOVEFILE_REPLACE_EXISTING : 0);
				if (!MoveFileExW(temporary.c_str(), path.c_str(), flags)) {
					throw std::runtime_error("JSON を保存できません。");
				}
			} catch (...) {
				std::error_code error;
				std::filesystem::remove(temporary, error);
				throw;
			}

			// 保存したパスと状態を記録し、ファイル一覧を更新する。
			openedPath_ = path;
			std::snprintf(saveName_.data(), saveName_.size(), "%s", filename.c_str());
			SetStatus("保存しました。 " + Utf8(path));
			RefreshFiles();
		} catch (const std::exception& e) {
			SetStatus(e.what(), true);
		}
	}

	///-------------------------------------------///
	/// ファイル操作と Undo・Redo のメニューを表示する
	///-------------------------------------------///
	void ParticleEditor::RenderFileMenu() {
		if (!ImGui::BeginMenuBar()) return;
		bool newEffect = false;
		bool openFile = false;
		if (ImGui::BeginMenu("ファイル")) {
			newEffect = ImGui::MenuItem("新規エフェクト");
			if (ImGui::MenuItem("JSON を開く")) {
				RefreshFiles();
				openFile = true;
			}
			ImGui::EndMenu();
		}

		// Undo・Redo の可否を表示し、操作したらプレビューも更新する。
		if (ImGui::BeginMenu("編集")) {
			if (ImGui::MenuItem("元に戻す", "Ctrl+Z", false, history_.CanUndo())) {
				effect_ = history_.Undo();
				if (preview_) RestartPreview();
			}
			if (ImGui::MenuItem("やり直す", "Ctrl+Y", false, history_.CanRedo())) {
				effect_ = history_.Redo();
				if (preview_) RestartPreview();
			}
			ImGui::EndMenu();
		}
		ImGui::EndMenuBar();
		if (newEffect) ImGui::OpenPopup("新規エフェクト");
		if (openFile) ImGui::OpenPopup("JSON を開く");
	}

	///-------------------------------------------///
	/// プレビューの再生・停止・繰り返しと発生位置の操作欄を表示する
	///-------------------------------------------///
	void ParticleEditor::RenderPreviewControls() {
		// 再生ボタンの入力をプレビューの再生状態に反映する。
		if (ImGui::Button(preview_ && !paused_ ? "一時停止" : "再生")) {
			if (preview_ && !paused_) paused_ = true;
			else {
				paused_ = false;
				if (!preview_ || preview_->IsFinish()) RestartPreview();
			}
		}
		ImGui::SameLine();
		if (ImGui::Button("最初から再生")) {
			paused_ = false;
			RestartPreview();
		}
		ImGui::SameLine();
		if (ImGui::Button("停止")) preview_.reset();
		ImGui::SameLine();
		ImGui::Checkbox("ループ", &loop_);
		if (preview_) {
			ImGui::SameLine();
			ImGui::Text("%u 粒子", preview_->GetActiveParticleCount());
		}
		if (ImGui::DragFloat3("プレビュー位置", &previewPosition_.x, 0.1f) && preview_) {
			preview_->SetEmitterPosition(previewPosition_);
		}
		ImGui::Checkbox("エミッターを移動（軌跡の確認）", &movingPreview_);
		if (original_ && ImGui::Checkbox("旧形式をプレビュー", &compareOriginal_)) RestartPreview();
	}

	///-------------------------------------------///
	/// エミッター一覧の選択・有効化・追加・複製・削除を処理する
	///-------------------------------------------///
	bool ParticleEditor::RenderEmitters() {
		bool changed = false;
		ImGui::TextUnformatted("エミッター");

		// エミッターごとの有効状態と選択を表示する。
		for (size_t index = 0; index < effect_.emitters.size(); ++index) {
			auto& emitter = effect_.emitters[index];
			ImGui::PushID(static_cast<int>(index));
			changed |= ImGui::Checkbox("##Enabled", &emitter.enabled);
			ImGui::SameLine();
			if (ImGui::Selectable((emitter.name + "###Select").c_str(), index == selectedEmitter_)) selectedEmitter_ = index;
			ImGui::PopID();
		}
		ImGui::BeginDisabled(effect_.emitters.size() >= ParticleEffectDefinition::kMaxEmitters);

		// エミッターの追加・複製・削除を処理する。
		if (ImGui::Button("追加")) {
			effect_.emitters.emplace_back();
			selectedEmitter_ = effect_.emitters.size() - 1;
			effect_.emitters.back().name = "Emitter " + std::to_string(selectedEmitter_ + 1);
			changed = true;
		}
		ImGui::SameLine();
		if (ImGui::Button("複製")) {
			auto copy = effect_.emitters[selectedEmitter_];
			copy.name += " Copy";
			effect_.emitters.push_back(std::move(copy));
			selectedEmitter_ = effect_.emitters.size() - 1;
			changed = true;
		}
		ImGui::EndDisabled();
		ImGui::BeginDisabled(effect_.emitters.size() <= 1);
		if (ImGui::Button("削除")) {
			effect_.emitters.erase(effect_.emitters.begin() + static_cast<std::ptrdiff_t>(selectedEmitter_));
			selectedEmitter_ = (std::min)(selectedEmitter_, effect_.emitters.size() - 1);
			changed = true;
		}
		ImGui::EndDisabled();
		return changed;
	}

	///-------------------------------------------///
	/// 発生・初期化・更新モジュール・描画の設定欄を表示する
	///-------------------------------------------///
	bool ParticleEditor::RenderStack(ParticleEmitterDefinition& emitter) {
		// 更新モジュールの列挙順に対応する表示名
		static constexpr const char* kModuleLabels[]{
			"重力", "加速度", "速度から位置を更新", "回転", "寿命に沿った色",
			"寿命に沿ったサイズ", "エミッター追従", "速度減衰", "渦巻き", "回転の影響", "Z軸スピン"
		};
		static_assert(std::size(kModuleLabels) == ParticleUpdateProgram::kMaxModules);

		auto& settings = emitter.settings;
		auto& emission = settings.emission;
		auto& physics = settings.physics;
		auto& appearance = settings.appearance;
		bool changed = EditText("エミッター名", emitter.name);

		// 発生方式と容量、方式ごとの発生数や間隔を編集する。
		if (ImGui::CollapsingHeader("発生", ImGuiTreeNodeFlags_DefaultOpen)) {
			int capacity = static_cast<int>(settings.maxInstance);
			if (ImGui::DragInt("最大粒子数", &capacity, 1.0f, 1, 10000, "%d", ImGuiSliderFlags_AlwaysClamp)) {
				settings.maxInstance = static_cast<uint32_t>(capacity);
				changed = true;
			}
			int mode = settings.advanced.isTrajectoryParticle ? 2 : emission.isBurst ? 1 : 0;
			if (ImGui::Combo("発生方法", &mode, "連続\0バースト\0軌跡\0")) {
				settings.advanced.isTrajectoryParticle = mode == 2;
				emission.isBurst = mode == 1;
				if (emission.isBurst && emission.burstCount == 0) emission.burstCount = 10;
				changed = true;
			}
			if (mode == 0) {
				changed |= ImGui::DragFloat("秒あたりの発生数", &emission.emissionRate, 0.5f, 0.0f, 10000.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
				changed |= ImGui::DragFloat("発生間隔（秒）", &emission.frequency, 0.01f, 0.001f, 60.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
			}
			if (mode == 1) {
				int count = static_cast<int>(emission.burstCount);
				if (ImGui::DragInt("バースト数", &count, 1.0f, 0, 10000, "%d", ImGuiSliderFlags_AlwaysClamp)) {
					emission.burstCount = static_cast<uint32_t>(count);
					changed = true;
				}
			}
			if (mode == 2) {
				changed |= ImGui::DragFloat("軌跡の発生間隔", &settings.advanced.trailSpacing, 0.002f, 0.001f, 10.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
				changed |= ImGui::DragInt("1回の発生数", &settings.advanced.emissionPattern.particlesPerEmit, 1.0f, 1, 10000, "%d", ImGuiSliderFlags_AlwaysClamp);
			}
		}

		// 発生位置、初速、初期スケール、回転の範囲を編集する。
		if (ImGui::CollapsingHeader("粒子の初期化")) {
			changed |= ImGui::DragFloatRange2("寿命（秒）", &emission.lifetimeMin, &emission.lifetimeMax, 0.02f, 0.001f, 120.0f);
			changed |= ImGui::DragFloat3("発生位置のばらつき", &physics.explosionRange.x, 0.05f, 0.0f, 1000.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
			changed |= ImGui::Checkbox("初速をランダム化", &physics.useRandomVelocity);
			changed |= ImGui::DragFloat3("初速（最小）", &physics.velocityMin.x, 0.05f);
			changed |= ImGui::DragFloat3("初速（最大）", &physics.velocityMax.x, 0.05f);
			changed |= ImGui::DragFloat("上方向の初速加算", &physics.upwardForce, 0.05f);
			changed |= ImGui::ColorEdit4("初期色", &appearance.startColor.x, ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR);
			changed |= ImGui::DragFloat3("初期サイズ（最小）", &appearance.startScaleMin.x, 0.02f);
			changed |= ImGui::DragFloat3("初期サイズ（最大）", &appearance.startScaleMax.x, 0.02f);
			changed |= ImGui::Checkbox("初期回転をランダム化", &settings.rotation.randomInitialRotation);
			changed |= ImGui::DragFloat3("初期回転（最小）", &settings.rotation.initialRotationMin.x, 0.02f);
			if (settings.rotation.randomInitialRotation) {
				changed |= ImGui::DragFloat3("初期回転（最大）", &settings.rotation.initialRotationMax.x, 0.02f);
			}
		}

		// 更新モジュールを追加・並べ替え・削除し、各設定を編集する。
		if (ImGui::CollapsingHeader("粒子の更新", ImGuiTreeNodeFlags_DefaultOpen)) {
			if (ImGui::Button("更新モジュールを追加")) ImGui::OpenPopup("更新モジュール");
			if (ImGui::BeginPopup("更新モジュール")) {
				for (size_t index = 0; index < std::size(kModuleLabels); ++index) {
					const auto module = static_cast<Module>(index);
					if (std::ranges::find(emitter.modules, module) == emitter.modules.end() &&
						ImGui::MenuItem(kModuleLabels[index])) {
						emitter.modules.push_back(module);
						changed = true;
					}
				}
				ImGui::EndPopup();
			}
			for (size_t index = 0; index < emitter.modules.size(); ++index) {
				const auto module = emitter.modules[index];
				ImGui::PushID(static_cast<int>(module));
				const bool open = ImGui::TreeNodeEx(kModuleLabels[static_cast<size_t>(module)], ImGuiTreeNodeFlags_AllowOverlap);
				ImGui::PushID("order");
				ImGui::BeginDisabled(index == 0);
				ImGui::SameLine();
				const bool up = ImGui::SmallButton("上へ");
				ImGui::EndDisabled();
				ImGui::BeginDisabled(index + 1 == emitter.modules.size());
				ImGui::SameLine();
				const bool down = ImGui::SmallButton("下へ");
				ImGui::EndDisabled();
				ImGui::SameLine();
				const bool remove = ImGui::SmallButton("削除");
				ImGui::PopID();
				if (open) {
					changed |= EditUpdateModule(module, emitter);
					ImGui::TreePop();
				}
				ImGui::PopID();
				if (remove) {
					emitter.modules.erase(emitter.modules.begin() + static_cast<std::ptrdiff_t>(index));
					changed = true;
					break;
				}
				if (up || down) {
					std::swap(emitter.modules[index], emitter.modules[up ? index - 1 : index + 1]);
					changed = true;
					break;
				}
			}
		}

		// モデル、形状、テクスチャ、ブレンドなどの描画設定を編集する。
		if (ImGui::CollapsingHeader("描画")) {
			constexpr const char* models[]{ "plane", "sphere", "cube", "triangle" };
			int shape = static_cast<int>(settings.shape);
			if (ImGui::Combo("形状", &shape, "リング\0円柱\0モデル\0")) {
				settings.shape = static_cast<shapeType>(shape);
				changed = true;
			}
			changed |= SelectAsset("モデル", settings.modelName, models);
			changed |= SelectTexture(settings.modelName, appearance.texturePath);
			changed |= ImGui::Checkbox("カメラに正対", &emitter.billboard);
			int blend = static_cast<int>(emitter.blend);
			if (ImGui::Combo("ブレンド", &blend, "なし\0通常\0加算\0減算\0乗算\0スクリーン\0")) {
				emitter.blend = static_cast<BlendMode>(blend);
				changed = true;
			}
		}
		return changed;
	}

	///-------------------------------------------///
	/// エディターのウィンドウを描画し、ファイル操作と編集履歴を処理する
	///-------------------------------------------///
	void ParticleEditor::Render() {
		if (!visible_) return;
		const auto* viewport = ImGui::GetMainViewport();
		ImGui::SetNextWindowPos({ viewport->WorkPos.x + 14.0f, viewport->WorkPos.y + 18.0f }, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSize({
			(std::min)(658.0f, viewport->WorkSize.x * 0.49f),
			(std::min)(650.0f, viewport->WorkSize.y - 30.0f)
		}, ImGuiCond_FirstUseEver);
		if (!ImGui::Begin("パーティクルエディター###ParticleEffectEditor", &visible_, ImGuiWindowFlags_MenuBar)) {
			ImGui::End();
			return;
		}
		RenderFileMenu();

		// 新規作成とファイル選択のポップアップを処理する。
		if (ImGui::BeginPopup("新規エフェクト")) {
			ImGui::TextUnformatted("現在の編集を閉じて新規作成します。");
			if (ImGui::Button("新規作成")) {
				NewEffect();
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}
		if (ImGui::BeginPopup("JSON を開く")) {
			ImGui::TextUnformatted("開くと現在の編集を置き換えます。");
			if (files_.empty()) ImGui::TextUnformatted("保存済みの JSON はありません。");
			for (const auto& file : files_) {
				if (ImGui::Selectable(Utf8(file.filename()).c_str())) {
					Load(file);
					ImGui::CloseCurrentPopup();
				}
			}
			ImGui::EndPopup();
		}

		bool changed = EditText("エフェクト名", effect_.name);
		ImGui::InputText("JSON ファイル名", saveName_.data(), saveName_.size());
		ImGui::SameLine();

		// 保存と上書きの操作、結果のメッセージを表示する。
		if (ImGui::Button("保存")) Save();
		if (ImGui::BeginPopup("同名ファイルを置き換えますか？")) {
			ImGui::TextUnformatted(saveName_.data());
			if (ImGui::Button("置き換える")) {
				Save(true);
				ImGui::CloseCurrentPopup();
			}
			ImGui::SameLine();
			if (ImGui::Button("キャンセル")) ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
		}
		RenderPreviewControls();
		if (!status_.empty()) {
			if (error_) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.46f, 0.4f, 1.0f));
			ImGui::TextWrapped("%s", status_.c_str());
			if (error_) ImGui::PopStyleColor();
		}

		selectedEmitter_ = (std::min)(selectedEmitter_, effect_.emitters.size() - 1);
		if (ImGui::BeginChild("Emitters", ImVec2(168.0f, 0.0f), ImGuiChildFlags_Borders)) changed |= RenderEmitters();
		ImGui::EndChild();
		ImGui::SameLine();
		if (ImGui::BeginChild("Module stack", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders)) {
			changed |= RenderStack(effect_.emitters[selectedEmitter_]);
		}
		ImGui::EndChild();

		pendingEdit_ |= changed;

		// 入力操作が完了した時点で履歴に記録し、現在のプレビューへ反映する。
		if (pendingEdit_ && !ImGui::IsAnyItemActive()) {
			history_.PushState(effect_);
			pendingEdit_ = false;
			if (preview_ && !compareOriginal_) RestartPreview();
		}

		// テキスト入力中を除き、Undo と Redo のショートカットを受け付ける。
		if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::GetIO().WantTextInput) {
			if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Z) && history_.CanUndo()) {
				effect_ = history_.Undo();
				if (preview_) RestartPreview();
			}
			if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Y) && history_.CanRedo()) {
				effect_ = history_.Redo();
				if (preview_) RestartPreview();
			}
		}
		ImGui::End();
	}
}
#endif
