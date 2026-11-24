#pragma once

#include "Engine/DataInfo/OceanData.h"
#include "Math/Quaternion.h"
#include "Math/Vector2.h"
#include "Math/Vector3.h"
#include <string>
#include <vector>

namespace MiiEngine {
	/// JSONに保存するFFT Oceanの調整値。時間やGPUリソース寸法などの実行時データは含めない。
	struct FFTOceanPreset {
		Vector3 translate{};
		Quaternion rotate{};
		Vector3 scale{ 1.0f, 1.0f, 1.0f };
		float size = 1.0f;
		float tileScale = 1.0f;
		OceanParams oceanParams{};
		OceanRenderCB render{};
		float rippleWaveSpeed = 50.0f;
		float rippleDamping = 0.89f;
		Vector2 rippleInjectionUV{};
		float rippleTestRadius = 5.0f;
		float rippleTestStrength = 1.0f;
	};

	/// FFT OceanプリセットのJSON入出力と保存先一覧を管理する。
	class FFTOceanPresetStore {
	public:
		static bool Save(const std::string& name, const FFTOceanPreset& preset, std::string& message);
		static bool Load(const std::string& name, FFTOceanPreset& preset, std::string& message);
		static bool Exists(const std::string& name);
		static std::vector<std::string> List();
	};
}
