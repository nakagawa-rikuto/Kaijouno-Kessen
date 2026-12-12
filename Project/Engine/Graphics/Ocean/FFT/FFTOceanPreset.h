#pragma once

///===Include===///
// エンジン
#include "Engine/DataInfo/OceanData.h"
// 数学
#include "Math/Quaternion.h"
#include "Math/Vector2.h"
#include "Math/Vector3.h"
// C++ 標準ライブラリ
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
		/// <summary>
		/// 海面プリセットを JSON ファイルに保存する。
		/// </summary>
		static bool Save(const std::string& name, const FFTOceanPreset& preset, std::string& message);

		/// <summary>
		/// JSON プリセットの形式と値を確認して読み込む。
		/// </summary>
		static bool Load(const std::string& name, FFTOceanPreset& preset, std::string& message);

		/// <summary>
		/// 指定したプリセットの JSON ファイルが存在するか確認する。
		/// </summary>
		static bool Exists(const std::string& name);

		/// <summary>
		/// 読み込み可能な名前の JSON プリセットを名前順で返す。
		/// </summary>
		static std::vector<std::string> List();

	private: ///===メンバ変数===///
		// プリセット JSON の保存先
		static constexpr char kPresetDirectory_[] = "Resource/Json/OceanPresets";
	};
}
