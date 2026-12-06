#pragma once
/// ===Include=== ///
// C++
#include <vector>
#include <algorithm>
// Math
#include "Math/Vector4.h"

namespace MiiEngine {
	// 一つのキーフレーム
	template<typename T>
	struct Keyframe {
		float time; // 時間
		T value;    // 値
	};

	///=====================================================///
	///  カーブクラス
	///=====================================================///
	class FloatCurve {
	public:
		std::vector<Keyframe<float>> keys;

		/// <summary>
		/// 時刻 0 と 1 に既定値を持つ浮動小数点カーブを作る。
		/// </summary>
		FloatCurve();

		/// <summary>
		/// 指定した時刻の値を前後のキーフレームから線形補間する。
		/// </summary>
		float Evaluate(float time) const;
	};

	///=====================================================///
	/// カラーグラデーションクラス
	///=====================================================///
	class ColorGradient {
	public:
		std::vector<Keyframe<Vector4>> keys;

		/// <summary>
		/// 時刻 0 と 1 に既定の色を持つグラデーションを作る。
		/// </summary>
		ColorGradient();

		/// <summary>
		/// 指定した時刻の RGBA を前後のキーフレームの色から線形補間する。
		/// </summary>
		Vector4 Evaluate(float time) const;
	};
}
