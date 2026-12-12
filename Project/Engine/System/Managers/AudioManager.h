#pragma once
///===Include===///
// Engine
#include "Engine/Core/ComPtr.h"
// C++
#include <array>
#include <memory>
// waveの読み込み
#include <xaudio2.h> 
// mp3の読み込み
#include <mfapi.h>
// 外部ライブラリ・Windows SDK
#include <mfobjects.h>
#include <mfidl.h>
#include <mfreadwrite.h>
// c++
#include <string>
#include <unordered_map>
// リンク
#pragma comment(lib, "xaudio2.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")

namespace MiiEngine {
	// 音声データ
	struct SoundData {
		// 波形フォーマット
		WAVEFORMATEX wfex;
		// バッファの先頭アドレス
		std::unique_ptr<BYTE[]> pBuffer;
		// バッファのサイズ
		unsigned int bufferSize;
	};

	///=====================================================///
	/// オーディオ
	///=====================================================///
	class AudioManager {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		AudioManager() = default;

		/// <summary>
		/// デストラクタ。
		/// </summary>
		~AudioManager();

		/// <summary>
		/// 初期化処理
		/// </summary>
		void Initialize();

		/// <summary>
		/// 音声データの読み込み処理
		/// </summary>
		/// <param name="key">読み込むリソースを識別するためのキー。</param>
		/// <param name="filename">読み込むファイルのパスまたは名前。</param>
		/// <param name="isMP3">ファイルがMP3形式であるかを示すフラグ。trueの場合はMP3として処理されます。</param>
		void Load(const std::string& key, const std::string& filename, bool isMP3);

		/// <summary>
		/// 音声データの解放処理
		/// </summary>
		/// <param name="key">アンロードする対象を識別する文字列キー。</param>
		void Unload(const std::string& key);

		/// <summary>
		/// 音声データの一括解放処理
		/// </summary>
		void UnloadAll();

		/// <summary>
		/// サウンドの再生処理
		/// </summary>
		/// <param name="key">再生対象を識別する文字列キー。</param>
		/// <param name="loop">再生をループするかどうかを示すフラグ。true の場合は繰り返し再生し、false（既定値）は一度だけ再生します。</param>
		void Play(const std::string& key, bool loop = false);

		/// <summary>
		/// サウンドの停止処理
		/// </summary>
		/// <param name="key">停止対象を識別する文字列キー。</param>
		void Stop(const std::string& key);

		/// <summary>
		/// 全てのサウンドを停止処理
		/// </summary>
		void StopAll();

	public: ///===Setter===///
		// サウンドの音量設定処理
		void SetVolume(const std::string& key, float volume);
		// サウンド全体の音量設定処理
		void SetVolumeAll(float volume);
		// 再生速度の設定処理
		void SetPitch(const std::string& key, float pitch);

	public: ///===Getter===///
		// マスターボイスの全体音量を返す。
		float GetVolumeAll() const;

	private: ///===メンバ変数===///
		ComPtr<IXAudio2> xAudio2_;
		IXAudio2MasteringVoice* masterVoice_ = nullptr;
		// 短い間隔で鳴る効果音を、同じ音につき最大4つまで重ねる。
		using SourceVoices = std::array<IXAudio2SourceVoice*, 4>;
		std::unordered_map<std::string, SourceVoices> sourceVoices_;

		// 音声データ
		std::unordered_map<std::string, SoundData> soundDates_;

	private: ///===メンバ関数===///

		/// <summary>
		/// WAVファイルの読み込み処理
		/// </summary>
		/// <param name="filename">読み込む WAV ファイルのパスまたはファイル名。</param>
		/// <returns>読み込まれた音声データを格納した SoundData。サンプル、チャンネル数、サンプリングレートなどを含みます。</returns>
		SoundData LoadWave(const std::string& filename);

		/// <summary>
		/// MP3ファイルの読み込み処理
		/// </summary>
		/// <param name="filename読み込むMP3ファイルのパスまたはファイル名。e"></param>
		/// <returns>読み込まれた音声データを表すSoundData。読み込みやデコードに失敗した場合の挙動は実装依存です。ns></returns>
		SoundData LoadMP3(const std::string& filename);

		/// <summary>
		/// サウンドのアンロード処理
		/// </summary>
		/// <param name="data">アンロードするサウンドデータへの参照。関数はこの参照に関連するリソースを解放します。</param>
		void UnloadSoundData(SoundData& data);
	};
}
