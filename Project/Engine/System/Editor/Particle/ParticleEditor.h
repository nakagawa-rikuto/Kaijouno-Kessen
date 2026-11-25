#pragma once
#ifdef USE_IMGUI
#include "ParticleHistory.h"
#include <array>
#include <filesystem>
#include <memory>
#include <optional>

namespace MiiEngine {
	class ParticleGroup;

	class ParticleEditor {
	public:
		ParticleEditor();
		~ParticleEditor();
		void Initialize();
		void Update();
		void Render();
		void DrawPreview();
		void ToggleVisibility();
		void SetVisible(bool visible);
		bool IsVisible() const;

	private:
		static constexpr const char* kSaveDirectory = "Resource/Json/Particles";
		ParticleEffectDefinition effect_;
		std::optional<ParticleEffectDefinition> original_;
		ParticleHistory history_;
		size_t selectedEmitter_ = 0;
		bool visible_ = false;
		bool pendingEdit_ = false;

		std::unique_ptr<ParticleGroup> preview_;
		Vector3 previewPosition_{};
		float previewTime_ = 0.0f;
		bool paused_ = false;
		bool loop_ = true;
		bool movingPreview_ = false;
		bool compareOriginal_ = false;

		std::array<char, 256> saveName_{};
		std::filesystem::path openedPath_;
		std::vector<std::filesystem::path> files_;
		std::string status_;
		bool error_ = false;

		void NewEffect();
		void RefreshFiles();
		void Load(const std::filesystem::path& path);
		void Save(bool overwrite = false);
		void SetStatus(std::string text, bool error = false);
		void ResetHistory();
		void RestartPreview();
		bool RenderEmitters();
		bool RenderStack(ParticleEmitterDefinition& emitter);
		void RenderPreviewControls();
		void RenderFileMenu();
	};
}
#endif
