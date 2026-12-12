///===Include===///
// 対応するヘッダー
#include "AudioManager.h"
// C++
#include <cassert>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <vector>

namespace MiiEngine {
	// チャンクヘッダ
	struct ChunkHeader {
		char id[4];    // チャック毎のID
		int32_t size;  // チャンクサイズ 
	};

	// RIFFヘッダチャンク
	struct RiffHeader {
		ChunkHeader chunk; // "RIFF"
		char type[4];      // "WAVE"
	};

	// FMIチャンク
	struct FormatChunk {
		ChunkHeader chunk;  // "fmt"
		WAVEFORMATEX fmt;   // 波形フォーマット
	};


	///-------------------------------------------///
	/// 音量の設定
	///-------------------------------------------///
	void AudioManager::SetVolume(const std::string& key, float volume) {
		const auto it = sourceVoices_.find(key);
		if (it == sourceVoices_.end()) {
			return;
		}
		for (auto* voice : it->second) {
			if (voice) {
				voice->SetVolume(volume);
			}
		}
	}

	///-------------------------------------------///
	/// 全ての音量の設定
	///-------------------------------------------///
	void AudioManager::SetVolumeAll(float volume) {
		masterVoice_->SetVolume(volume);
	}

	///-------------------------------------------///
	/// 再生速度の設定
	///-------------------------------------------///
	void AudioManager::SetPitch(const std::string& key, float pitch) {
		const auto it = sourceVoices_.find(key);
		if (it == sourceVoices_.end()) {
			return;
		}
		for (auto* voice : it->second) {
			if (voice) {
				voice->SetFrequencyRatio(pitch);
			}
		}
	}

	///-------------------------------------------///
	/// マスターボイスの全体音量を返す。
	///-------------------------------------------///
	float AudioManager::GetVolumeAll() const {
		float volume = 1.0f;
		masterVoice_->GetVolume(&volume);
		return volume;
	}

	///-------------------------------------------///
	///
	///-------------------------------------------///
	AudioManager::~AudioManager() {
		StopAll();
		if (masterVoice_) {
			masterVoice_->DestroyVoice();
			masterVoice_ = nullptr;
		}
		xAudio2_.Reset();
	}

	///-------------------------------------------///
	///
	///-------------------------------------------///
	void AudioManager::Initialize() {
		HRESULT result;

		// XAudioエンジンのインスタンスを生成
		result = XAudio2Create(&xAudio2_, 0, XAUDIO2_DEFAULT_PROCESSOR);
		assert(SUCCEEDED(result));

		// マスターボイスを生成
		result = xAudio2_->CreateMasteringVoice(&masterVoice_);
		assert(SUCCEEDED(result));
	}

	///-------------------------------------------///
	/// 音声データの読み込み
	///-------------------------------------------///
	void AudioManager::Load(const std::string& key, const std::string& filename, bool isMP3) {
		// 既に存在する場合はスキップ
		if (soundDates_.find(key) != soundDates_.end()) {
			return; // 何もしない
		}
		auto sound = isMP3 ? LoadMP3(filename) : LoadWave(filename);
		if (sound.bufferSize > 0) {
			soundDates_.emplace(key, std::move(sound));
		}
	}

	///-------------------------------------------///
	/// 音声データの解放
	///-------------------------------------------///
	void AudioManager::Unload(const std::string& key) {
		Stop(key);
		auto it = soundDates_.find(key);
		if (it != soundDates_.end()) {
			UnloadSoundData(it->second);
			soundDates_.erase(it);
		}
	}

	///-------------------------------------------///
	/// 音声データの一括開放
	///-------------------------------------------///
	void AudioManager::UnloadAll() {
		StopAll();
		for (auto& pair : soundDates_) {
			UnloadSoundData(pair.second);
		}
		soundDates_.clear(); // コンテナをクリア
	}

	///-------------------------------------------///
	/// サウンドの再生
	///-------------------------------------------///
	void AudioManager::Play(const std::string& key, bool loop) {
		// 登録済みの音声データを探す。
		const auto it = soundDates_.find(key);
		if (it == soundDates_.end()) {
			return; // BGMは曲ファイルがあるときだけ再生する。
		}

		// ループ再生と効果音で使うボイスの数を決め、空きボイスを探す。
		auto& voices = sourceVoices_[key];
		const size_t voiceCount = loop ? 1 : voices.size();
		for (size_t i = 0; i < voiceCount; ++i) {
			auto& voice = voices[i];
			if (voice) {
				XAUDIO2_VOICE_STATE state{};
				voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
				if (state.BuffersQueued > 0) {
					continue;
				}
			}

			const bool newVoice = voice == nullptr;
			if (newVoice && FAILED(xAudio2_->CreateSourceVoice(&voice, &it->second.wfex))) {
				return;
			}

			// 音声データとループ設定をボイスに渡して再生する。
			XAUDIO2_BUFFER buffer{};
			buffer.pAudioData = it->second.pBuffer.get();
			buffer.AudioBytes = it->second.bufferSize;
			buffer.Flags = XAUDIO2_END_OF_STREAM;
			buffer.LoopCount = loop ? XAUDIO2_LOOP_INFINITE : 0;
			if (FAILED(voice->SubmitSourceBuffer(&buffer)) || (newVoice && FAILED(voice->Start()))) {
				voice->DestroyVoice();
				voice = nullptr;
			}
			return;
		}
	}

	///-------------------------------------------///
	/// サウンドの停止
	///-------------------------------------------///
	void AudioManager::Stop(const std::string& key) {
		// 再生中の音声から対象キーを探して停止する。
		const auto it = sourceVoices_.find(key);
		if (it == sourceVoices_.end()) {
			return;
		}
		for (auto* voice : it->second) {
			if (voice) {
				voice->DestroyVoice();
			}
		}
		sourceVoices_.erase(it);
	}

	///-------------------------------------------///
	/// 全てのサウンドを停止
	///-------------------------------------------///
	void AudioManager::StopAll() {
		while (!sourceVoices_.empty()) {
			Stop(sourceVoices_.begin()->first);
		}
	}

	///-------------------------------------------///
	/// 音声データの読み込み(Wave)
	///-------------------------------------------///
	SoundData AudioManager::LoadWave(const std::string& filename) {
		// WAV ファイルを開き、読み取れる範囲を確定する。
		std::ifstream file(filename, std::ios::binary | std::ios::ate);
		const auto fileSize = static_cast<std::streamoff>(file.tellg());
		file.seekg(0);

		RiffHeader riff{};
		if (!file.read(reinterpret_cast<char*>(&riff), sizeof(riff)) ||
			std::memcmp(riff.chunk.id, "RIFF", 4) != 0 || std::memcmp(riff.type, "WAVE", 4) != 0) {
			return {};
		}
		const auto riffEnd = std::streamoff{8} + riff.chunk.size;
		if (riffEnd > fileSize) {
			return {};
		}

		SoundData sound{};
		ChunkHeader chunk{};
		constexpr auto kPcmFormatSize = 16;
		while (static_cast<std::streamoff>(file.tellg()) + static_cast<std::streamoff>(sizeof(chunk)) <= riffEnd &&
			file.read(reinterpret_cast<char*>(&chunk), sizeof(chunk))) {
			const auto chunkEnd = static_cast<std::streamoff>(file.tellg()) + chunk.size + (chunk.size & 1);
			if (chunk.size < 0 || chunkEnd > riffEnd) {
				return {};
			}

			if (std::memcmp(chunk.id, "fmt ", 4) == 0) {
				if (chunk.size < kPcmFormatSize ||
					!file.read(reinterpret_cast<char*>(&sound.wfex), kPcmFormatSize) ||
					sound.wfex.nChannels == 0 || sound.wfex.nChannels > XAUDIO2_MAX_AUDIO_CHANNELS ||
					sound.wfex.wBitsPerSample == 0 || sound.wfex.wBitsPerSample > 32 ||
					sound.wfex.wBitsPerSample % 8 != 0 ||
					sound.wfex.nBlockAlign != sound.wfex.nChannels * sound.wfex.wBitsPerSample / 8 ||
					sound.wfex.nSamplesPerSec < XAUDIO2_MIN_SAMPLE_RATE ||
					sound.wfex.nSamplesPerSec > XAUDIO2_MAX_SAMPLE_RATE ||
					sound.wfex.nAvgBytesPerSec != sound.wfex.nSamplesPerSec * sound.wfex.nBlockAlign) {
					return {};
				}
				const bool isPcm = sound.wfex.wFormatTag == WAVE_FORMAT_PCM;
				const bool isFloat = sound.wfex.wFormatTag == WAVE_FORMAT_IEEE_FLOAT && sound.wfex.wBitsPerSample == 32;
				if (!isPcm && !isFloat) {
					return {};
				}
			} else if (std::memcmp(chunk.id, "data", 4) == 0) {
				if (sound.wfex.nBlockAlign == 0 || chunk.size == 0 ||
					chunk.size % sound.wfex.nBlockAlign != 0 ||
					static_cast<unsigned int>(chunk.size) > XAUDIO2_MAX_BUFFER_BYTES) {
					return {};
				}
				auto buffer = std::make_unique<BYTE[]>(static_cast<size_t>(chunk.size));
				if (!file.read(reinterpret_cast<char*>(buffer.get()), chunk.size)) {
					return {};
				}
				sound.pBuffer = std::move(buffer);
				sound.bufferSize = static_cast<unsigned int>(chunk.size);
				return sound;
			}

			if (!file.seekg(chunkEnd)) {
				return {};
			}
		}
		return {};
	}

	///-------------------------------------------///
	/// 音声データの読み込み(MP3)
	///-------------------------------------------///
	SoundData AudioManager::LoadMP3(const std::string& filename) {

		/// ===ファイルオープン=== ///
		// ファイル名を wide 文字列に変換
		int wideSize = MultiByteToWideChar(CP_ACP, 0, filename.c_str(), -1, nullptr, 0);
		std::wstring wideFilename(wideSize, 0);
		MultiByteToWideChar(CP_ACP, 0, filename.c_str(), -1, &wideFilename[0], wideSize);

		// Media Foundation の初期化
		HRESULT result = MFStartup(MF_VERSION);
		assert(SUCCEEDED(result));

		// SourceReader を作成
		IMFSourceReader* sourceReader = nullptr;
		result = MFCreateSourceReaderFromURL(wideFilename.c_str(), nullptr, &sourceReader);
		assert(SUCCEEDED(result));

		/// ===音声データ読み込み=== ///
		// 出力形式を PCM 形式に設定
		IMFMediaType* audioType = nullptr;
		result = MFCreateMediaType(&audioType);
		assert(SUCCEEDED(result));
		result = audioType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
		assert(SUCCEEDED(result));
		result = audioType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
		assert(SUCCEEDED(result));
		result = sourceReader->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, audioType);
		assert(SUCCEEDED(result));

		// PCM 形式のフォーマットを取得
		IMFMediaType* outputType = nullptr;
		result = sourceReader->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, &outputType);
		assert(SUCCEEDED(result));

		WAVEFORMATEX* pWaveFormat = nullptr;
		UINT32 cbFormat = 0;
		result = MFCreateWaveFormatExFromMFMediaType(outputType, &pWaveFormat, &cbFormat);
		assert(SUCCEEDED(result));

		// フォーマットを保存
		FormatChunk format = {};
		memcpy(&format.fmt, pWaveFormat, sizeof(WAVEFORMATEX));
		CoTaskMemFree(pWaveFormat);
		outputType->Release();

		/// ===音声データをバッファに読み込み=== ///
		ChunkHeader data = {};
		std::vector<BYTE> buffer;

		while (true) {
			IMFSample* sample = nullptr;
			DWORD flags = 0;
			result = sourceReader->ReadSample((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, nullptr, &flags, nullptr, &sample);
			if (flags & MF_SOURCE_READERF_ENDOFSTREAM) {
				break; // データの終端に到達
			}
			assert(SUCCEEDED(result));

			if (sample) {
				IMFMediaBuffer* mediaBuffer = nullptr;
				result = sample->ConvertToContiguousBuffer(&mediaBuffer);
				assert(SUCCEEDED(result));

				BYTE* audioData = nullptr;
				DWORD audioDataLength = 0;
				result = mediaBuffer->Lock(&audioData, nullptr, &audioDataLength);
				assert(SUCCEEDED(result));

				// データをバッファに追加
				buffer.insert(buffer.end(), audioData, audioData + audioDataLength);

				result = mediaBuffer->Unlock();
				assert(SUCCEEDED(result));
				mediaBuffer->Release();
				sample->Release();
			}
		}

		// Data チャンクのデータ部をセット
		data.size = static_cast<uint32_t>(buffer.size());
		auto pBuffer = std::make_unique<BYTE[]>(data.size);
		memcpy(pBuffer.get(), buffer.data(), data.size);

		// リソース解放
		sourceReader->Release();
		audioType->Release();
		MFShutdown();

		/// ====読み込んだ音声データ==== ///
		SoundData soundData = {};
		soundData.wfex = format.fmt; // フォーマットを設定
		soundData.pBuffer = std::move(pBuffer);
		soundData.bufferSize = data.size;

		return soundData;
	}

	///-------------------------------------------///
	/// 音声データの解放
	///-------------------------------------------///
	void AudioManager::UnloadSoundData(SoundData& soundData) {
		// バッファのメモリを解放
		soundData.pBuffer.reset();
		soundData.bufferSize = 0;
		soundData.wfex = {};
	}
}
