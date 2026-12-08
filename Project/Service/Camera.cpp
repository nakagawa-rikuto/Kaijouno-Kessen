#include "Camera.h"
// CameraManager
#include "Engine/System/Managers/CameraManager.h"
// Locator
#include "Locator.h"

namespace Service {
	///-------------------------------------------///
	/// カメラマネージャーに指定名とカメラの参照を登録する
	///-------------------------------------------///
	void Camera::AddCamera(const std::string& name, MiiEngine::CameraCommon* camera) {
		Locator::GetCameraManager()->AddCamera(name, camera);
	}

	///-------------------------------------------///
	/// カメラマネージャーから指定名の登録を解除する
	///-------------------------------------------///
	void Camera::Remove(const std::string& name) {
		Locator::GetCameraManager()->RemoveCamera(name);
	}

	///-------------------------------------------///
	/// 指定名の存在確認をカメラマネージャーへ委譲する
	///-------------------------------------------///
	void Camera::HasCamera(const std::string& name) {
		Locator::GetCameraManager()->HasCamera(name);
	}

	///-------------------------------------------///
	/// カメラマネージャーで選択中のカメラを取得する
	///-------------------------------------------///
	MiiEngine::CameraCommon* Camera::GetActiveCamera() {
		return Locator::GetCameraManager()->GetActiveCamera();
	}

	///-------------------------------------------///
	/// 指定名のカメラをアクティブにするようマネージャーへ依頼する
	///-------------------------------------------///
	void Camera::SetActiveCamera(const std::string& name) {
		Locator::GetCameraManager()->SetActiveCamera(name);
	}
}
