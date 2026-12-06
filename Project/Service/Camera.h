#pragma once
/// ===Include=== ///
// c++
#include <string>
#include <memory>

/// ===前方宣言=== ///
namespace MiiEngine {
	class CameraCommon;
}

namespace Service {
	///=====================================================///
	/// カメラマネージャーへの操作を提供するサービス
	///=====================================================///
	class Camera {
	public:
		/// <summary>
		/// カメラマネージャーに指定名とカメラの参照を登録する。
		/// </summary>
		/// <param name="name">登録するカメラの識別名を示す文字列。</param>
		/// <param name="camera">登録する CameraCommon を指す非所有ポインター。</param>
		static void AddCamera(const std::string& name, MiiEngine::CameraCommon* camera);

		/// <summary>
		/// カメラマネージャーから指定名の登録を解除する。
		/// </summary>
		/// <param name="name">削除対象の名前を指定する文字列（const std::string&）。</param>
		static void Remove(const std::string& name);

		/// <summary>
		/// 指定名の存在確認をカメラマネージャーへ委譲する。
		/// </summary>
		/// <param name="name">確認対象のカメラ名を表す文字列参照。</param>
		static void HasCamera(const std::string& name);

		/// <summary>
		/// カメラマネージャーで選択中のカメラを取得する。
		/// </summary>
		/// <returns>アクティブな CameraCommon を指すポインタ。アクティブなカメラが存在しない場合は nullptr を返します。</returns>
		static MiiEngine::CameraCommon* GetActiveCamera();

		/// <summary>
		/// 指定名のカメラをアクティブにするようマネージャーへ依頼する。
		/// </summary>
		/// <param name="name">アクティブにするカメラの名前。</param>
		static void SetActiveCamera(const std::string& name);
	};
}
