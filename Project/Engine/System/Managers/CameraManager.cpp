///===Include===///
// 対応するヘッダー
#include "CameraManager.h"
// Camera
#include "Engine/Camera/NormalCamera.h"
#include "Engine/Camera/FollowCamera.h"
// C++
#include <cassert>

namespace MiiEngine {
	///-------------------------------------------///
	/// 登録カメラとアクティブカメラを持たない状態で管理を開始する
	///-------------------------------------------///
	CameraManager::CameraManager() = default;

	///-------------------------------------------///
	/// 名前で登録を検索し、描画に使うアクティブカメラを切り替える
	///-------------------------------------------///
	void CameraManager::SetActiveCamera(const std::string& name) {
		// アクティブにするカメラを名前で検索し、登録がない場合はアサートで知らせる。
		auto it = cameras_.find(name);
		if (it != cameras_.end()) {
			activeCamera_ = it->second;
		} else {
			assert(false && "指定されたカメラが存在しません");
		}
	}

	///-------------------------------------------///
	/// 指定名がカメラの登録一覧にあるか確認する
	///-------------------------------------------///
	bool CameraManager::HasCamera(const std::string& name) const {
		return cameras_.find(name) != cameras_.end();
	}

	///-------------------------------------------///
	/// 指定名のカメラを取得し、登録がなければ nullptr を返す
	///-------------------------------------------///
	CameraCommon* CameraManager::GetCamera(const std::string& name) const {
		auto it = cameras_.find(name);
		if (it != cameras_.end()) {
			return it->second;
		}
		return nullptr;
	}

	///-------------------------------------------///
	/// 現在のアクティブカメラを指すポインターを返す
	///-------------------------------------------///
	CameraCommon* CameraManager::GetActiveCamera() const {
		return activeCamera_;
	}

	///-------------------------------------------///
	/// アクティブカメラの参照を外し、登録一覧を空にする
	///-------------------------------------------///
	CameraManager::~CameraManager() {
		// アクティブ参照と登録一覧を解除する。
		activeCamera_ = nullptr;
		cameras_.clear();
	}

	///-------------------------------------------///
	/// 登録されている各カメラのフレーム更新を呼び出す
	///-------------------------------------------///
	void CameraManager::UpdateAllCameras() {
		// 登録済みのカメラを順に更新する。
		for (auto& [name, camera] : cameras_) {
			camera->Update();
		}
	}

	///-------------------------------------------///
	/// 指定名でカメラを登録し、アクティブカメラが未設定ならそのカメラを選ぶ
	///-------------------------------------------///
	void CameraManager::AddCamera(const std::string& name, CameraCommon* camera) {
		// 名前とカメラへの参照を登録する。
		cameras_[name] = camera;

		// アクティブカメラが未設定なら、今回登録したカメラを使う。
		if (!activeCamera_) {
			activeCamera_ = cameras_[name];
		}
	}

	///-------------------------------------------///
	/// 指定名の登録を解除し、使用中のカメラを外した場合はアクティブ参照も解除する
	///-------------------------------------------///
	void CameraManager::RemoveCamera(const std::string& name) {
		// 指定名の登録を探し、アクティブ参照を必要に応じて解除してから登録を消す。
		auto it = cameras_.find(name);
		if (it != cameras_.end()) {
			// 使用中のカメラであればアクティブ参照を解除する。
			if (activeCamera_ == it->second) {
				activeCamera_ = nullptr;
			}
			cameras_.erase(it);
		}
	}
}
