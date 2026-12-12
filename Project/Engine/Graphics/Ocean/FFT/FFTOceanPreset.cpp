///===Include===///
// 対応するヘッダー
#include "FFTOceanPreset.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <json.hpp>
#include <stdexcept>

namespace MiiEngine {
	namespace {
		using json = nlohmann::json;

		///-------------------------------------------///
		/// ２次元ベクトルを JSON 配列へ変換する
		///-------------------------------------------///
		json ToJson(const Vector2& value) { return json::array({ value.x, value.y }); }

		///-------------------------------------------///
		/// ３次元ベクトルを JSON 配列へ変換する
		///-------------------------------------------///
		json ToJson(const Vector3& value) { return json::array({ value.x, value.y, value.z }); }

		///-------------------------------------------///
		/// クォータニオンを JSON 配列へ変換する
		///-------------------------------------------///
		json ToJson(const Quaternion& value) { return json::array({ value.x, value.y, value.z, value.w }); }

		///-------------------------------------------///
		/// プリセット名の長さとファイル名に使える文字を確認する
		///-------------------------------------------///
		bool IsSafeName(const std::string& name) {
			if (name.empty() || name.size() > 48) return false;
			for (unsigned char character : name) {
				if (!std::isalnum(character) && character != '_' && character != '-') return false;
			}
			return true;
		}

		///-------------------------------------------///
		/// JSON の数値を有限の浮動小数点値として読み取る
		///-------------------------------------------///
		bool ReadFloat(const json& object, const char* key, float& value) {
			if (!object.contains(key) || !object.at(key).is_number()) return false;
			value = object.at(key).get<float>();
			return std::isfinite(value);
		}

		///-------------------------------------------///
		/// JSON 配列から２次元ベクトルを読み取り、各成分が有限か確認する
		///-------------------------------------------///
		bool ReadVector2(const json& object, const char* key, Vector2& value) {
			if (!object.contains(key) || !object.at(key).is_array() || object.at(key).size() != 2) return false;
			value = { object.at(key)[0].get<float>(), object.at(key)[1].get<float>() };
			return std::isfinite(value.x) && std::isfinite(value.y);
		}

		///-------------------------------------------///
		/// JSON 配列から３次元ベクトルを読み取り、各成分が有限か確認する
		///-------------------------------------------///
		bool ReadVector3(const json& object, const char* key, Vector3& value) {
			if (!object.contains(key) || !object.at(key).is_array() || object.at(key).size() != 3) return false;
			value = { object.at(key)[0].get<float>(), object.at(key)[1].get<float>(), object.at(key)[2].get<float>() };
			return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
		}

		///-------------------------------------------///
		/// JSON 配列からクォータニオンを読み取り、各成分が有限か確認する
		///-------------------------------------------///
		bool ReadQuaternion(const json& object, const char* key, Quaternion& value) {
			if (!object.contains(key) || !object.at(key).is_array() || object.at(key).size() != 4) return false;
			value = { object.at(key)[0].get<float>(), object.at(key)[1].get<float>(), object.at(key)[2].get<float>(), object.at(key)[3].get<float>() };
			return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z) && std::isfinite(value.w);
		}
	}

	///-------------------------------------------///
	/// 海面プリセットを JSON ファイルに保存する
	///-------------------------------------------///
	bool FFTOceanPresetStore::Save(const std::string& name, const FFTOceanPreset& preset, std::string& message) {
		if (!IsSafeName(name)) {
			message = "プリセット名は英数字、_、-のみで指定してください。";
			return false;
		}

		try {
			// 保存先を用意してプリセットのファイルパスを決める。
			std::filesystem::create_directories(kPresetDirectory_);
			const std::filesystem::path filePath = std::filesystem::path{kPresetDirectory_} / (name + ".json");

			// 海面の変換、FFT、描画と波紋の設定を JSON にまとめる。
			const OceanParams& p = preset.oceanParams;
			const OceanRenderCB& r = preset.render;
			const json data = {
				{ "version", 1 },
				{ "transform", {
					{ "translate", ToJson(preset.translate) },
					{ "rotate", ToJson(preset.rotate) },
					{ "scale", ToJson(preset.scale) },
					{ "size", preset.size },
					{ "tileScale", preset.tileScale }
				} },
				{ "oceanParams", {
					{ "gridWidth", p.gridWidth },
					{ "windowSpeed", p.windowSpeed },
					{ "windDirection", ToJson(p.windDirection) },
					{ "amplitude", p.amplitude },
					{ "lambda", p.lambda },
					{ "foamThreshold", p.foamThreshold },
					{ "rippleFoamStrength", p.rippleFoamStrength },
					{ "rippleFoamThreshold", p.rippleFoamThreshold }
				} },
				{ "render", {
					{ "sunDirection", ToJson(r.sunDirection) },
					{ "sunPower", r.sunPower },
					{ "sunColor", ToJson(r.sunColor) },
					{ "fresnelBias", r.fresnelBias },
					{ "deepColor", ToJson(r.deepColor) },
					{ "roughness", r.roughness },
					{ "shallowColor", ToJson(r.shallowColor) },
					{ "sssStrength", r.sssStrength },
					{ "foamColor", ToJson(r.foamColor) },
					{ "foamSoftness", r.foamSoftness },
					{ "skyColorHorizon", ToJson(r.skyColorHorizon) },
					{ "useEnvironmentMap", r.useEnvironmentMap },
					{ "skyColorZenith", ToJson(r.skyColorZenith) },
					{ "OceanOpacity", r.OceanOpacity },
					{ "foamScrollSpeed", r.foamScrollSpeed },
					{ "refractionStrength", r.refractionStrength },
					{ "longWaveAmplitude", r.longWaveAmplitude },
					{ "longWaveCycles", r.longWaveCycles },
					{ "longWaveSpeed", r.longWaveSpeed },
					{ "useShallowWater", r.useShallowWater },
					{ "screenRefraction", r.screenRefraction },
					{ "waterAbsorption", r.waterAbsorption },
					{ "causticsStrength", r.causticsStrength },
					{ "causticsScale", r.causticsScale },
					{ "causticsSpeed", r.causticsSpeed },
					{ "detailNormalStrength", r.detailNormalStrength }
				} },
				{ "ripple", {
					{ "waveSpeed", preset.rippleWaveSpeed },
					{ "damping", preset.rippleDamping },
					{ "injectionUV", ToJson(preset.rippleInjectionUV) },
					{ "testRadius", preset.rippleTestRadius },
					{ "testStrength", preset.rippleTestStrength }
				} }
			};

			// JSON を書き込み、書き込み結果を確認する。
			std::ofstream file(filePath);
			if (!file.is_open()) {
				message = "プリセットファイルを開けませんでした。";
				return false;
			}
			file << data.dump(4);
			if (!file.good()) {
				message = "プリセットファイルへの書き込みに失敗しました。";
				return false;
			}
			message = "保存しました: " + filePath.string();
			return true;
		} catch (const std::exception& error) {
			message = std::string("保存に失敗しました: ") + error.what();
			return false;
		}
	}

	///-------------------------------------------///
	/// JSON プリセットの形式と値を確認して読み込む
	///-------------------------------------------///
	bool FFTOceanPresetStore::Load(const std::string& name, FFTOceanPreset& preset, std::string& message) {
		if (!IsSafeName(name)) {
			message = "プリセット名は英数字、_、-のみで指定してください。";
			return false;
		}

		// 指定されたプリセットファイルを開く。
		const std::filesystem::path filePath = std::filesystem::path{kPresetDirectory_} / (name + ".json");
		std::ifstream file(filePath);
		if (!file.is_open()) {
			message = "プリセットが見つかりません: " + filePath.string();
			return false;
		}

		try {
			// JSON を読み込み、対応する形式のバージョンか確認する。
			json data;
			file >> data;
			if (data.at("version").get<int>() != 1) {
				throw std::runtime_error("サポートしていないプリセット形式です。");
			}

			// 設定値を一時データに読み込み、必須項目と値を検証する。
			FFTOceanPreset candidate{};
			const json& t = data.at("transform");
			const json& p = data.at("oceanParams");
			const json& r = data.at("render");
			const json& ripple = data.at("ripple");
			const bool valid =
				ReadVector3(t, "translate", candidate.translate) && ReadVector3(t, "scale", candidate.scale) &&
				ReadQuaternion(t, "rotate", candidate.rotate) && ReadFloat(t, "size", candidate.size) &&
				ReadFloat(t, "tileScale", candidate.tileScale) &&
				ReadFloat(p, "gridWidth", candidate.oceanParams.gridWidth) &&
				ReadFloat(p, "windowSpeed", candidate.oceanParams.windowSpeed) &&
				ReadVector2(p, "windDirection", candidate.oceanParams.windDirection) &&
				ReadFloat(p, "amplitude", candidate.oceanParams.amplitude) &&
				ReadFloat(p, "lambda", candidate.oceanParams.lambda) &&
				ReadFloat(p, "foamThreshold", candidate.oceanParams.foamThreshold) &&
				ReadFloat(p, "rippleFoamStrength", candidate.oceanParams.rippleFoamStrength) &&
				ReadFloat(p, "rippleFoamThreshold", candidate.oceanParams.rippleFoamThreshold) &&
				ReadVector3(r, "sunDirection", candidate.render.sunDirection) &&
				ReadFloat(r, "sunPower", candidate.render.sunPower) &&
				ReadVector3(r, "sunColor", candidate.render.sunColor) &&
				ReadFloat(r, "fresnelBias", candidate.render.fresnelBias) &&
				ReadVector3(r, "deepColor", candidate.render.deepColor) &&
				ReadFloat(r, "roughness", candidate.render.roughness) &&
				ReadVector3(r, "shallowColor", candidate.render.shallowColor) &&
				ReadFloat(r, "sssStrength", candidate.render.sssStrength) &&
				ReadVector3(r, "foamColor", candidate.render.foamColor) &&
				ReadFloat(r, "foamSoftness", candidate.render.foamSoftness) &&
				ReadVector3(r, "skyColorHorizon", candidate.render.skyColorHorizon) &&
				ReadFloat(r, "useEnvironmentMap", candidate.render.useEnvironmentMap) &&
				ReadVector3(r, "skyColorZenith", candidate.render.skyColorZenith) &&
				ReadFloat(r, "OceanOpacity", candidate.render.OceanOpacity) &&
				ReadFloat(r, "foamScrollSpeed", candidate.render.foamScrollSpeed) &&
				ReadFloat(r, "refractionStrength", candidate.render.refractionStrength) &&
				ReadFloat(r, "longWaveAmplitude", candidate.render.longWaveAmplitude) &&
				ReadFloat(r, "longWaveCycles", candidate.render.longWaveCycles) &&
				ReadFloat(r, "longWaveSpeed", candidate.render.longWaveSpeed) &&
				ReadFloat(r, "useShallowWater", candidate.render.useShallowWater) &&
				ReadFloat(r, "screenRefraction", candidate.render.screenRefraction) &&
				ReadFloat(r, "waterAbsorption", candidate.render.waterAbsorption) &&
				ReadFloat(r, "causticsStrength", candidate.render.causticsStrength) &&
				ReadFloat(r, "causticsScale", candidate.render.causticsScale) &&
				ReadFloat(r, "causticsSpeed", candidate.render.causticsSpeed) &&
				ReadFloat(r, "detailNormalStrength", candidate.render.detailNormalStrength) &&
				ReadFloat(ripple, "waveSpeed", candidate.rippleWaveSpeed) &&
				ReadFloat(ripple, "damping", candidate.rippleDamping) &&
				ReadVector2(ripple, "injectionUV", candidate.rippleInjectionUV) &&
				ReadFloat(ripple, "testRadius", candidate.rippleTestRadius) &&
				ReadFloat(ripple, "testStrength", candidate.rippleTestStrength);
			if (!valid) {
				throw std::runtime_error("必須パラメーターが不足しているか、数値が不正です。");
			}

			// 検証に成功した設定を呼び出し元へ渡す。
			preset = candidate;
			message = "適用しました: " + filePath.string();
			return true;
		} catch (const std::exception& error) {
			message = std::string("読み込みに失敗しました: ") + error.what();
			return false;
		}
	}

	///-------------------------------------------///
	/// 指定したプリセットの JSON ファイルが存在するか確認する
	///-------------------------------------------///
	bool FFTOceanPresetStore::Exists(const std::string& name) {
		if (!IsSafeName(name)) return false;
		std::error_code error;
		return std::filesystem::exists(std::filesystem::path{kPresetDirectory_} / (name + ".json"), error) && !error;
	}

	///-------------------------------------------///
	/// 読み込み可能な名前の JSON プリセットを名前順で返す
	///-------------------------------------------///
	std::vector<std::string> FFTOceanPresetStore::List() {
		std::vector<std::string> names;
		std::error_code error;
		if (!std::filesystem::exists(kPresetDirectory_, error) || error) return names;

		// 使用可能な名前を持つ JSON ファイルを収集する。
		for (std::filesystem::directory_iterator it(kPresetDirectory_, error), end; !error && it != end; it.increment(error)) {
			if (it->is_regular_file(error) && it->path().extension() == ".json") {
				const std::string name = it->path().stem().string();
				if (IsSafeName(name)) names.push_back(name);
			}
		}
		std::sort(names.begin(), names.end());
		return names;
	}
}
