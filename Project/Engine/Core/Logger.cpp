///===Include===///
// 対応するヘッダー
#include "Logger.h"

namespace MiiEngine {
	///-------------------------------------------///
	/// 出力ウィンドウの文字表示
	///-------------------------------------------///
	void Log(const std::string& message) {

		OutputDebugStringA(message.c_str());
	}

	///-------------------------------------------///
	/// 出力ウィンドウの文字表示
	///-------------------------------------------///
	void Log(const std::wstring& message) {

		OutputDebugStringW(message.c_str());
	}

	///-------------------------------------------///
	/// string->wstringに変換
	///-------------------------------------------///
	std::wstring ConvertString(const std::string& str) {

		// 出力に必要な文字数を確認してから文字コードを変換する。
		if (str.empty()) {
			return std::wstring();
		}

		auto sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<const char*>(&str[0]), static_cast<int>(str.size()), NULL, 0);
		if (sizeNeeded == 0) {
			return std::wstring();
		}
		std::wstring result(sizeNeeded, 0);
		MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<const char*>(&str[0]), static_cast<int>(str.size()), &result[0], sizeNeeded);
		return result;
	}

	///-------------------------------------------///
	/// wstring->stringに変換
	///-------------------------------------------///
	std::string ConvertString(const std::wstring& str) {

		// 出力に必要な文字数を確認してから文字コードを変換する。
		if (str.empty()) {
			return std::string();
		}

		auto sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), NULL, 0, NULL, NULL);
		if (sizeNeeded == 0) {
			return std::string();
		}
		std::string result(sizeNeeded, 0);
		WideCharToMultiByte(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), result.data(), sizeNeeded, NULL, NULL);
		return result;
	}
}