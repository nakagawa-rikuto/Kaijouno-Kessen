///===Include===///
// 対応するヘッダー
#include "GameStage.h"
// Service
#include "Service/GraphicsResourceGetter.h"
#include "Service/DeltaTime.h"
// Math
#include "Math/TransformationMath.h"
// ImGui
#ifdef USE_IMGUI
// 外部ライブラリ・Windows SDK
#include <imgui.h>
#endif // USE_IMGUI

///-------------------------------------------///
/// デストラクタ
///-------------------------------------------///
GameStage::~GameStage() {
	objects_.clear();
	Oceans_.reset();
	grounds_.clear();
}

///-------------------------------------------///
/// 初期化　
///-------------------------------------------///
void GameStage::Initialize(const std::string& levelData) {

	// ステージデータを読み込む
	LoadStageData(levelData);
	movementArea_.InitializeBoundary(Oceans_->GetAABB().max.y);
}

///-------------------------------------------///
/// 更新
///-------------------------------------------///
void GameStage::Update(const Vector3& playerPosition) {

	// GroundOceanの更新
#ifdef USE_IMGUI
	Oceans_->ShowImGui();
#endif // USE_IMGUI
	Oceans_->Update();
	movementArea_.UpdateBoundary(playerPosition);

	// Groundの更新
	for (const auto& ground : grounds_) {
		if (ground) {
			ground->Update();
		}
	}

	// オブジェクトの更新
	const float deltaTime = Service::DeltaTime::GetDeltaTime();
	for (const auto& obj : objects_) {
		if (obj) {
			obj->UpdateBuoyancy(*Oceans_, deltaTime);
			obj->Update();
		}
	}
}

///-------------------------------------------///
/// 描画
///-------------------------------------------///
void GameStage::Draw(MiiEngine::BlendMode mode) {

	// GroundOceanの更新
	for (const auto& ground : grounds_) {
		if (ground) {
			ground->Draw(mode);
		}
	}

	// オブジェクトの描画
	for (const auto& obj : objects_) {
		if (obj) {
			obj->Draw(mode);
		}
	}

	// GroundOceanの更新
	Oceans_->Draw();
}

///-------------------------------------------///
/// ステージデータを読み込む関数
///-------------------------------------------///
void GameStage::LoadStageData(const std::string& stageData) {
	// レベルデータの取得
	LevelData* levelData = Service::GraphicsResourceGetter::GetLevelData(stageData);

	// オブジェクト分回す
	for (const auto& stage : levelData->objects) {
		if (stage.classType == LevelData::ClassTypeLevel::Ground) {

			if (stage.fileName == "Ocean") {
				Oceans_ = std::make_unique<GroundOcean>();
				Oceans_->Initialize();
				Oceans_->SetTranslate(stage.translation);
				Oceans_->Update();
			} else {
				// Object3dの生成
				std::unique_ptr<Ground> ground = std::make_unique<Ground>();
				ground->GameInit(stage.fileName);

				// 座標設定
				ground->SetTranslate(stage.translation);
				ground->SetRotate(Math::EulerToQuaternion(stage.rotation));
				ground->SetScale(stage.scaling);

				// HalfSizeの設定
				ground->SetHalfSize(stage.colliderInfo2 * 0.5f);

				// 一回更新
				ground->Update();

				// 配列に追加
				grounds_.emplace_back(std::move(ground));
			}
			continue;

		} else if (stage.classType == LevelData::ClassTypeLevel::Object) {
			std::unique_ptr<StageObject> object = std::make_unique<StageObject>();
			object->GameInit(stage.fileName);

			// Transformを設定
			object->SetTranslate(stage.translation);
			object->SetRotate(Math::EulerToQuaternion(stage.rotation));
			object->SetScale(stage.scaling);
			if (stage.buoyancyDensity > 0.0f && stage.colliderType == LevelData::ColliderTypeLevel::OBB) {
				object->EnableBuoyancy(stage.colliderInfo2 * 0.5f, stage.buoyancyDensity);
			}

			// 一回更新
			object->Update();

			// 配列に追加
			objects_.emplace_back(std::move(object));
			continue;

		} else {
			// その他のクラスは無視
			continue;
		}
	}
}
