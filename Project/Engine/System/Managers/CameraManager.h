#pragma once
///===Include===///
// CameraCommon
#include "Engine/Camera/Base/CameraCommon.h"
// C++
#include <unordered_map>
#include <string>
#include <memory>

namespace MiiEngine {
	///=====================================================///
	/// カメラマネージャ
	///=====================================================///
	class CameraManager {
	public:
		/// <summary>
		/// 登録カメラとアクティブカメラを持たない状態で管理を開始する。
		/// </summary>
		CameraManager();

		/// <summary>
		/// アクティブカメラの参照を外し、登録一覧を空にする。
		/// </summary>
		~CameraManager();

		/// <summary>
		/// 登録されている各カメラのフレーム更新を呼び出す。
		/// </summary>
		void UpdateAllCameras();

		/// <summary>
		/// 指定名でカメラを登録し、アクティブカメラが未設定ならそのカメラを選ぶ。
		/// </summary>
		/// <param name="name">追加するカメラの識別名（const std::string&）。</param>
		/// <param name="camera">登録する CameraCommon を指す非所有ポインター。</param>
		void AddCamera(const std::string& name, CameraCommon* camera);

		/// <summary>
		/// 指定名の登録を解除し、使用中のカメラを外した場合はアクティブ参照も解除する。
		/// </summary>
		/// <param name="name">削除対象のカメラの名前。</param>
		void RemoveCamera(const std::string& name);

	public: ///===Setter===///
		// 名前で登録を検索し、描画に使うアクティブカメラを切り替える。
		void SetActiveCamera(const std::string& name);

	public: ///===Getter===///
		// 指定名がカメラの登録一覧にあるか確認する。
		bool HasCamera(const std::string& name) const;
		// 指定名のカメラを取得し、登録がなければ nullptr を返す。
		CameraCommon* GetCamera(const std::string& name) const;
		// 現在のアクティブカメラを指すポインターを返す。
		CameraCommon* GetActiveCamera() const;

	private: ///===メンバ変数===///
		// カメラ名と非所有ポインターの対応
		std::unordered_map<std::string, CameraCommon*> cameras_;

		// 現在アクティブなカメラ
		CameraCommon* activeCamera_ = nullptr;
	};
}
