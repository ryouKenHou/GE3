#include "TitleScene.h"
#include "SceneManager.h"
#include "GamePlayScene.h"
#include <memory>
int TitleScene::a = 0;

void TitleScene::Initialize(EngineCommon* engineCommon, SceneManager* sceneManager) {
	engineCommon_ = engineCommon;
	sceneManager_ = sceneManager;
	a++;
	// Initialize title resources if needed
	spriteCommon_ = std::make_unique<SpriteCommon>();
	spriteCommon_->Initialize(engineCommon_);

	b_ = std::make_unique<Sprite>();
	b_->Initialize(engineCommon_, spriteCommon_.get());
	b_->SetTexture("resources/texture/title.png");

	transformSprite_.scale = { 1280.0f,720.0f,1.0f };
	transformSprite_.translation = { 0.f, 0.f, 0.f };

	engineCommon_->LoadAudio("ui", "resources/sound/ui.mp3");
	engineCommon_->LoadAudio("bgm", "resources/sound/bgm.mp3");

	if(a==1)engineCommon_->PlayAudio("bgm", true, 0.5f);
}

void TitleScene::Finalize() {
	// Clean up title resources
}

void TitleScene::Update() {
	engineCommon_->GetInputSystem().Update();
	timer_++;
	// Press Space or Enter to transition to the Gameplay Scene state
	if (timer_ > 30) {
		if (engineCommon_->GetInputSystem().IsKeyTriggered(DIK_SPACE) || engineCommon_->GetInputSystem().IsKeyTriggered(DIK_RETURN) || engineCommon_->GetInputSystem().IsGamePadButtonHeld(XINPUT_GAMEPAD_A)) {
			sceneManager_->ChangeScene(std::make_unique<GamePlayScene>());
			engineCommon_->PlayAudio("ui");
		}
	}

	Matrix4x4 orthoProjection = Matrix4x4::MakeOrthographicMatrix(
		0.0f, 0.0f, static_cast<float>(kClientWidth_), static_cast<float>(kClientHeight_), 0.0f, 100.0f);
	b_->SetTransform(transformSprite_);
	b_->SetUVTransform(uvTransformSprite_);
	b_->UpdateTransforms(orthoProjection);
}

void TitleScene::Draw() {
	// Render title screen graphics / UI here
	engineCommon_->PreDraw();
	spriteCommon_->PreDraw();
	b_->Draw();

#ifdef _DEBUG
	ImGui::Begin("window");
	ImGui::Text(" ");
	ImGui::Text("------- sprite -----------------");
	Transform spriteTransform = b_->GetTransform();
	ImGui::DragFloat3("sprite transform", &spriteTransform.translation.x, 0.1f);
	ImGui::DragFloat3("sprite rotation", &spriteTransform.rotation.x, 0.1f);
	ImGui::DragFloat3("sprite scale", &spriteTransform.scale.x, 0.1f);
	b_->SetTransform(spriteTransform);
	Transform spriteUVTransform = b_->GetUVTransform();
	ImGui::DragFloat2("sprite uv transform", &spriteUVTransform.translation.x, 0.01f);
	ImGui::DragFloat2("sprite uv scale", &spriteUVTransform.scale.x, 0.01f);
	ImGui::DragFloat("sprite uv rotation", &spriteUVTransform.rotation.z, 0.01f);
	b_->SetUVTransform(spriteUVTransform);
	ImGui::End();
	ImGui::Render();
#endif
	engineCommon_->DrawOutlinePass();
	engineCommon_->PostDraw();
}