#include "GamePlayScene.h"
#include "SceneManager.h"
#include "TitleScene.h"

void GamePlayScene::Initialize(EngineCommon* engineCommon, SceneManager* sceneManager) {
    engineCommon_ = engineCommon;
    sceneManager_ = sceneManager;
    spriteCommon_ = &engineCommon_->GetSpriteCommon();

    

    kClientWidth_ = WindowManager::kClientWidth;
    kClientHeight_ = WindowManager::kClientHeight;

    // NOTE: EngineCommon is already initialized once in Framework::Initialize() — do not call Initialize() again here.
    spriteCommon_->Initialize(engineCommon_);

    Transform cameraTransform{ {1.0f,1.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,-5.0f} };
    debugCamera_ = std::make_unique<DebugCamera>();
    debugCamera_->Initialize(kClientWidth_, kClientHeight_, cameraTransform);
    debugCamera_->SetLookAtEnabled(true);

    model_ = std::make_unique<Model>();
    model_->Initialize(engineCommon_);
    model_->LoadModel("resources/05_02", "plane.obj");

    a_ = std::make_unique<Object3D>();
    a_->Initialize(engineCommon_);
    a_->SetModel(model_.get());

    a2_ = std::make_unique<Object3D>();
    a2_->Initialize(engineCommon_);
    a2_->SetModel(model_.get());
    Transform a2Transform = { {10.f,10.f,3.f}, {-1.571f, -3.f, 0.f}, {0.f,-0.45f,0.f} };
	a2_->SetTransform(a2Transform);
    Material materialData2 = a2_->GetMaterialData();
    materialData2.color = { 0.05f,0.05f,0.05f,1.f };
    a2_->SetMaterialData(materialData2);

    

    ball_ = std::make_unique<Model>();
    ball_->Initialize(engineCommon_);
    ball_->UsingTemplateModel(1);

    engineCommon_->GetParticleManager().CreateFireEffect("torch1", { 0.0f, 0.0f, 0.0f });

    // One-shot burst emitter reused for every enemy death (continuousEmit=false; Emit() fires particles manually).
    {
        EmitterParams burstParams;
        burstParams.type = ParticleType::Turbulence;
        burstParams.continuousEmit = false;
        burstParams.colorStart = { 0.2f, 0.5f, 1.0f, 1.0f };
        burstParams.colorEnd = { 0.1f, 0.2f,1.0f, 0.0f };
        burstParams.velocityMin = { -3.0f, 1.0f, -3.0f };
        burstParams.velocityMax = { 3.0f, 4.0f, 3.0f };
        burstParams.lifeTimeMin = 0.3f;
        burstParams.lifeTimeMax = 0.6f;
        burstParams.scaleStartMin = 0.35f;
        burstParams.scaleStartMax = 0.5f;
        burstParams.scaleEndMin = 0.0f;
        burstParams.scaleEndMax = 0.0f;
        engineCommon_->GetParticleManager().CreateEmitter("enemy_death_burst", 256, burstParams);
    }


	playerModel_ = std::make_unique<Model>();
	playerModel_->Initialize(engineCommon_);
	playerModel_->LoadModel("resources/models/player", "al4_2_player.obj");

	swordModel_ = std::make_unique<Model>();
	swordModel_->Initialize(engineCommon_);
	swordModel_->LoadModel("resources/models/player", "al4_2_sword.obj");

	skyDomeModel_ = std::make_unique<Model>();
    skyDomeModel_->Initialize(engineCommon_);
    skyDomeModel_->LoadModel("resources/models/skyDome", "SkyDome.obj");

    enemyModel_ = std::make_unique<Model>();
    enemyModel_->Initialize(engineCommon_);
    enemyModel_->LoadModel("resources/models/enemy", "enemy.obj");

    b_ = std::make_unique<Sprite>();
    b_->Initialize(engineCommon_, spriteCommon_);
    b_->SetTexture("resources/circle.png");

    enemySpawner_.Initialize(enemyModel_.get());
    enemySpawner_.SetItemModel(swordModel_.get());
    enemySpawner_.SetSpawnInterval(5.0f);
    enemySpawner_.SetSpawnRange(8.0f, 15.0f);

    enemyBulletModel_ = std::make_unique<Model>();
    enemyBulletModel_->Initialize(engineCommon_);
    enemyBulletModel_->UsingTemplateModel(1);
    enemySpawner_.SetBulletModel(enemyBulletModel_.get());

    GameObjectManager::GetInstance().Initialize(engineCommon_);
    player_ = GameObjectManager::GetInstance().CreateGameObject<Player>("Player", playerModel_.get());
    player_->SetPosition({0.f,0.7f,0.f});
    player_->SetBulletModel(swordModel_.get());
    //player_->SetShowCollider(true);

    GameObject* skyDome = GameObjectManager::GetInstance().CreateGameObject<GameObject>("SkyDome", skyDomeModel_.get());

    lastFrameTime_ = std::chrono::steady_clock::now();

    DirectionalLight* directionalLightData = engineCommon_->GetDirectionalLightData();
    directionalLightData->direction = {1.6f, -0.7f, 0.f};

    backGroundModel_ = std::make_unique<Model>();
    backGroundModel_->Initialize(engineCommon_);
    backGroundModel_->LoadModel("resources/models/Background", "al4_2_BG.obj");
	GameObject* background = GameObjectManager::GetInstance().CreateGameObject<GameObject>("Background", backGroundModel_.get());
	background->SetTransform({ {0.6f,0.6f,0.6f}, {0.0f,0.0f,0.0f}, {0.0f,-0.8f,0.0f} });
    
    engineCommon_->LoadAudio("hit", "resources/sound/hit.mp3");
    engineCommon_->LoadAudio("shoot", "resources/sound/shoot.mp3");
    engineCommon_->LoadAudio("stun", "resources/sound/stun.mp3");
    engineCommon_->LoadAudio("dead", "resources/sound/dead.mp3");

    gameOverSprite_ = std::make_unique<Sprite>();
    gameOverSprite_->Initialize(engineCommon_, spriteCommon_);
    gameOverSprite_->SetTexture("resources/texture/gameover.png");
    transformSpriteGameOver_.scale = { 640.f*2.f, 360.f*2.f, 2.0f };
    transformSpriteGameOver_.translation = { 0.f, 0.f, 0.f };

    scoreUiSprite_ = std::make_unique<Sprite>();
    scoreUiSprite_->Initialize(engineCommon_, spriteCommon_);
    scoreUiSprite_->SetTexture("resources/texture/Font/score.png");
    transformScoreUiSprite_.scale = { 640.f * 0.2f, 360.f * 0.2f,1.0f };
    transformScoreUiSprite_.translation = defaultScoreSpriteTranslation_ - Vector3{ 0.f, 70.f, 0.f };

    scoreSprite_ = std::make_unique<Sprite>();
    scoreSprite_->Initialize(engineCommon_, spriteCommon_);
    for (int i = 0; i < kScoreDigitCount; ++i) {
        scoreDigitSprites_[i] = std::make_unique<Sprite>();
        scoreDigitSprites_[i]->Initialize(engineCommon_, spriteCommon_);
        scoreDigitSprites_[i]->SetTexture("resources/texture/Font/nums.png");
    }
    scoreSprite_->SetTexture("resources/texture/Font/nums.png");
    transformScoreSprite_.scale = { 640.f * 0.2f, 360.f * 0.2f,1.0f };
    transformScoreSprite_.translation = defaultScoreSpriteTranslation_;
    uvTransformScoreSprite_.scale = {  0.1f,  0.99f, 1.f };
    uvTransformScoreSprite_.translation = { 0.0f, 0.0f,0.f };

    countdownDigitSprites_ = std::make_unique<Sprite>();
    countdownDigitSprites_->Initialize(engineCommon_, spriteCommon_);
    countdownDigitSprites_->SetTexture("resources/texture/Font/nums.png");
    countdownDigitTransforms_.scale = { 640.f * 0.2f, 360.f * 0.2f, 1.0f };
    countdownDigitTransforms_.translation = countdownBaseTranslation_;
    countdownDigitUvTransforms_.scale = {0.1f,   0.99f, 1.f };
    countdownDigitUvTransforms_.translation = { 0.0f, 0.0f, 0.0f };
}

void GamePlayScene::Finalize() {
    // unique_ptr members clean themselves up automatically; explicit reset()
    // here just makes teardown order explicit/deterministic.
    a_.reset();
    model_.reset();
    b_.reset();
    ball_.reset();
    debugCamera_.reset();
    spriteCommon_ = nullptr;

	GameObjectManager::GetInstance().Clear();
}

void GamePlayScene::Update() {
    engineCommon_->GetInputSystem().Update();

	float deltaTime = 1.f/60.f;

	if(!gameOver_)timer_ += deltaTime;
	if (timer_>1.f && int(timer_) % 2 == 0) {
        timer_ = 0;
		score_++;
    }

    BYTE* keyboardState = engineCommon_->GetInputSystem().getKeyboardState();

    if (keyboardState[DIK_CAPSLOCK]) {
        OutputDebugStringA("Hit 0.\n");
    }

    if (engineCommon_->GetInputSystem().IsKeyTriggered(DIK_CAPSLOCK)) {
        OutputDebugStringA("Hit 1.\n");
    }

    if (engineCommon_->GetInputSystem().IsKeyHeld(DIK_CAPSLOCK)) {
        OutputDebugStringA("Hit 2.\n");
    }

    debugCamera_->Update(engineCommon_->GetInputSystem().getKeyboardState());
	if (cameraFollowPlayer_) {
		GameObject* player = GameObjectManager::GetInstance().Find("Player");
		if (player) {
			Vector3 playerPos = player->GetTransform().translation;
			debugCamera_->SetTranslation(playerPos + CameraFollowOffset_);
            debugCamera_->SetLookAtTarget(playerPos);
		}
	}
    

    frameCount_++;

    auto currentFrameTime = std::chrono::steady_clock::now();
    deltaTime_ = std::chrono::duration<float>(currentFrameTime - lastFrameTime_).count();
    lastFrameTime_ = currentFrameTime;

    // plane
	a_->UpdateTransforms(debugCamera_->getViewProjectionMatrix());

    // plane2    
    
	a2_->UpdateTransforms(debugCamera_->getViewProjectionMatrix());

    // sprite
    Matrix4x4 orthoProjection = Matrix4x4::MakeOrthographicMatrix(
        0.0f, 0.0f, static_cast<float>(kClientWidth_), static_cast<float>(kClientHeight_), 0.0f, 100.0f
    );

	b_->UpdateTransforms(orthoProjection);

    // ball
    Matrix4x4 worldMatrixBall = Matrix4x4::MakeAffineMatrix(transformball_.scale, transformball_.rotation, transformball_.translation);
    Matrix4x4 wvpMatrixBall = worldMatrixBall * debugCamera_->getViewProjectionMatrix();
    *ball_->wvpData = { wvpMatrixBall, worldMatrixBall };
    //ball_->materialData_->uvTransform = Matrix4x4::MakeAffineMatrix(uvTransformBall_.scale, uvTransformBall_.rotation, uvTransformBall_.translation);

    GameObjectManager::GetInstance().Update(deltaTime, debugCamera_->getViewProjectionMatrix());

    GameObject* playerForSpawn = GameObjectManager::GetInstance().Find("Player");
    if (playerForSpawn) {
        enemySpawner_.Update(deltaTime, playerForSpawn->GetPosition());
    }

    
	gameOverSprite_->SetTransform(transformSpriteGameOver_);
    gameOverSprite_->SetUVTransform(uvTransformSprite_);
	gameOverSprite_->UpdateTransforms(orthoProjection);
	
    scoreUiSprite_->SetTransform(transformScoreUiSprite_);
    scoreUiSprite_->SetUVTransform(uvTransformScoreUiSprite_);
    scoreUiSprite_->UpdateTransforms(orthoProjection);
    
    countdownDigitSprites_->SetTransform(countdownDigitTransforms_);
    countdownDigitSprites_->SetUVTransform(countdownDigitUvTransforms_);
    countdownDigitSprites_->UpdateTransforms(orthoProjection);

    scoreSprite_->SetTransform(transformScoreSprite_);
    scoreSprite_->SetUVTransform(uvTransformScoreSprite_);
    scoreSprite_->UpdateTransforms(orthoProjection);
    
    {
        // ---- 4-digit score display ----
        // Extracts each decimal digit of score_ (clamped to 0-9999) and positions
        // 4 digit sprites side-by-side, reusing the same digit sheet convention as
        // scoreSprite_: uvTransform.translation.x = digitValue * 0.1f selects which
        // digit glyph to show, and scale {0.1f, 0.99f, 1.f} crops to one glyph.
        int clampedScore = score_;
        if (clampedScore < 0) clampedScore = 0;
        if (clampedScore > 9999) clampedScore = 9999;

        int digits[kScoreDigitCount];
        int remaining = clampedScore;
        for (int i = kScoreDigitCount - 1; i >= 0; --i) {
            digits[i] = remaining % 10;
            remaining /= 10;
        }

		countdownDigitUvTransforms_.translation.x = static_cast<float>(player_->GetHealth()) * 0.1f;


        // Horizontal distance (in screen pixels, matching transformScoreSprite_'s
        // space) between each digit. Tune this if digits overlap or have gaps.
        const float kDigitSpacing = 100.0f;

        for (int i = 0; i < kScoreDigitCount; ++i) {
            scoreDigitTransforms_[i] = transformScoreSprite_;
            scoreDigitTransforms_[i].translation.x = transformScoreSprite_.translation.x + static_cast<float>(i) * kDigitSpacing;

            scoreDigitUvTransforms_[i] = uvTransformScoreSprite_;
            scoreDigitUvTransforms_[i].translation.x = static_cast<float>(digits[i]) * 0.1f;

            if (i != -1) {
                scoreDigitSprites_[i]->SetTransform(scoreDigitTransforms_[i]);
                scoreDigitSprites_[i]->SetUVTransform(scoreDigitUvTransforms_[i]);
            }
            scoreDigitSprites_[i]->UpdateTransforms(orthoProjection);
        }
    }
    //*scoreDigitSprites_[0]->wvpData = { wvpMatrixSpriteScore, worldMatrixSpriteScore };
    //scoreDigitSprites_[0]->materialData->uvTransform = Matrix4x4::MakeAffineMatrix(uvTransformScoreSprite_.scale, uvTransformScoreSprite_.rotation, uvTransformScoreSprite_.translation + Vector3{ 0.1f,0.f,0.f });

    // ---- Game Over detection ----
    if (!gameOver_ && player_->GetHealth() <= 0) {
        gameOver_ = true;
        gameOverTimer_ = 0.0f;
        transformScoreSprite_.translation = gameOverSpriteTranslation_;
        transformScoreUiSprite_.translation = gameOverSpriteTranslation_ - Vector3{ 0.f, 70.f, 0.f };
    }

    // While game over, left-click resets the run; skip all other gameplay
    // updates (shooting, map rotation, enemy/bullet logic) until reset.
    if (gameOver_) {
        gameOverTimer_ += deltaTime_;
		InputSystem& input = engineCommon_->GetInputSystem();
        if (gameOverTimer_ >= kGameOverInputDelay && (input.IsKeyHeld(DIK_SPACE) || input.IsGamePadButtonHeld(XINPUT_GAMEPAD_A))) {
            sceneManager_->ChangeScene(std::make_unique<TitleScene>());
        }
        return;
    }
}

void GamePlayScene::Draw() {
    engineCommon_->PreDraw();

    DirectionalLight* directionalLightData = engineCommon_->GetDirectionalLightData();

#ifdef _DEBUG
    ImGui::Begin("window");
	bool isControlEnabled = debugCamera_->IsControlEnabled();
    ImGui::Checkbox("camera control", &isControlEnabled);
    ImGui::Checkbox("camera followPlayer", &cameraFollowPlayer_);
    bool lookAtPlayer = debugCamera_->IsLookAtEnabled();
    ImGui::Checkbox("Look At Player", &lookAtPlayer);
    debugCamera_->SetLookAtEnabled(lookAtPlayer);
    debugCamera_->SetIsControlEnable(isControlEnabled);
	Vector3* cameraTranslation = debugCamera_->GetTranslation();
    ImGui::DragFloat3("camera Translation", &cameraTranslation->x, 0.1f);
	Vector3 cameraRotation = debugCamera_->GetRotation();
    ImGui::DragFloat3("camera Rotation", &cameraRotation.x, 0.1f);
	debugCamera_->SetRotation(cameraRotation);
	ImGui::DragFloat3("camera offset", &CameraFollowOffset_.x, 0.1f);

    ImGui::Text(" ");
    ImGui::Text("------- player -----------------");
	// Display player transform and allow editing
	GameObject* player = GameObjectManager::GetInstance().Find("Player");
	// Display player transform and allow editing
    if (player) {
        // Display player transform and allow editing
        Transform playerTransform = player->GetTransform();
        ImGui::DragFloat3("player Transform", &playerTransform.translation.x, 0.1f);
        ImGui::DragFloat3("player Rotation", &playerTransform.rotation.x, 0.1f);
        ImGui::DragFloat3("player Scale", &playerTransform.scale.x, 0.1f);
        player->SetTransform(playerTransform);

        if (ImGui::Button("Play flash")) {
            player->Flash({ 1.0f, 1.0f, 1.0f, 1.0f }, 0.5f);
        }
    }


    ImGui::Text(" ");
    ImGui::Text("------- plane -----------------");
    ImGui::Checkbox("Show Plane", &showPlane_);
	Transform transform = a_->GetTransform();
    ImGui::DragFloat3("plane Transform", &transform.translation.x, 0.1f);
    ImGui::DragFloat3("plane Rotation", &transform.rotation.x, 0.1f);
    ImGui::DragFloat3("plane Scale", &transform.scale.x, 0.1f);
	a_->SetTransform(transform);
    Transform uvTransform = a_->GetUVTransform();
    ImGui::DragFloat2("plane uv transform", &uvTransform.translation.x, 0.01f);
    ImGui::DragFloat2("plane uv scale", &uvTransform.scale.x, 0.01f);
    ImGui::DragFloat("plane uv rotation", &uvTransform.rotation.z, 0.01f);
	a_->SetUVTransform(uvTransform);

    ImGui::Text(" ");
    ImGui::Text("------- plane2 -----------------");
    ImGui::Checkbox("Show Plane2", &showPlane2_);
	Transform transform2 = a2_->GetTransform();
    ImGui::DragFloat3("plane2 Transform", &transform2.translation.x, 0.1f);
    ImGui::DragFloat3("plane2 Rotation", &transform2.rotation.x, 0.1f);
    ImGui::DragFloat3("plane2 Scale", &transform2.scale.x, 0.1f);
	a2_->SetTransform(transform2);
    Transform uvTransform2 = a2_->GetUVTransform();
    ImGui::DragFloat2("plane2 uv transform", &uvTransform2.translation.x, 0.01f);
    ImGui::DragFloat2("plane2 uv scale", &uvTransform2.scale.x, 0.01f);
    ImGui::DragFloat("plane2 uv rotation", &uvTransform2.rotation.z, 0.01f);
	a2_->SetUVTransform(uvTransform2);
	Material materialData2 = a2_->GetMaterialData();
	ImGui::DragFloat4("plane2 material color", &materialData2.color.x, 0.01f);
	a2_->SetMaterialData(materialData2);

    ImGui::Text(" ");
    ImGui::Text("------- sprite -----------------");
    ImGui::Checkbox("Show Sprite", &showSprite_);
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
    ImGui::Text(" ");
    ImGui::Text("------- sprite2 UI -----------------");
    Transform spriteTransform2 = scoreDigitSprites_[0]->GetTransform();
    ImGui::DragFloat3("sprite2 transform", &spriteTransform2.translation.x, 0.1f);
    ImGui::DragFloat3("sprite2 rotation", &spriteTransform2.rotation.x, 0.1f);
    ImGui::DragFloat3("sprite2 scale", &spriteTransform2.scale.x, 0.1f);
    scoreDigitSprites_[0]->SetTransform(spriteTransform2);
    Transform spriteUVTransform2 = scoreDigitSprites_[0]->GetUVTransform();
    ImGui::DragFloat2("sprite2 uv transform", &spriteUVTransform2.translation.x, 0.01f);
    ImGui::DragFloat2("sprite2 uv scale", &spriteUVTransform2.scale.x, 0.01f);
    ImGui::DragFloat("sprite2 uv rotation", &spriteUVTransform2.rotation.z, 0.01f);
    scoreDigitSprites_[0]->SetUVTransform(spriteUVTransform2);

    ImGui::Text(" ");
    ImGui::Text("------- ball -----------------");
    ImGui::Checkbox("Show Ball", &showBall_);
    ImGui::DragFloat3("ball transform", &transformball_.translation.x, 0.1f);
    ImGui::DragFloat3("ball rotation", &transformball_.rotation.x, 0.1f);
    ImGui::DragFloat3("ball scale", &transformball_.scale.x, 0.1f);
    ImGui::DragFloat2("ball uv transform", &uvTransformBall_.translation.x, 0.01f);
    ImGui::DragFloat2("ball uv scale", &uvTransformBall_.scale.x, 0.01f);
    ImGui::DragFloat("ball uv rotation", &uvTransformBall_.rotation.z, 0.01f);

    ImGui::Text(" ");
    ImGui::Text("------- lighting -----------------");
    ImGui::ColorEdit4("directionalLightColor", &directionalLightData->color.x);
    ImGui::DragFloat3("DirectionalLightDirection", &directionalLightData->direction.x, 0.1f);
    ImGui::DragFloat("DirectionalLightIntensity", &directionalLightData->intensity, 0.1f);

    //ImGui::Text(" 0: no lighting");
    //ImGui::Text(" 1: half lambert");
    //ImGui::Text(" 2: lambert");
    //ImGui::DragInt("EnableLighting", &ball_->materialData->enableLighting, 0.1f, 0, 2);
    //a_->SetEnableLighting(ball_->materialData->enableLighting);

    ImGui::Text(" ");
    ImGui::Text("------- audio -----------------");
    if (ImGui::Button("Play Audio")) {
        engineCommon_->PlayAudio("Test");
    }

    ImGui::End();

    GameObjectManager::GetInstance().DrawImGuiWindow();
#endif

    if (showBall_) ball_->Draw();
    if (showPlane_) a_->Draw();
    if (showPlane2_) a2_->Draw();     
    GameObjectManager::GetInstance().Draw();

    engineCommon_->GetParticleManager().Update(
        deltaTime_,
        debugCamera_->GetBillboardMatrix(),
        debugCamera_->getViewProjectionMatrix()
    );
    engineCommon_->GetParticleManager().Draw();

#ifdef _DEBUG
    engineCommon_->GetParticleManager().DrawImGui();
    ImGui::Render();
#endif

    // Composite the Roberts Cross outline from the offscreen scene color/normal/depth into the
    // backbuffer before sprites/UI so only the 3D world gets outlined.
    

    spriteCommon_->PreDraw();
    if (gameOver_) gameOverSprite_->Draw();
    else countdownDigitSprites_->Draw();
    //for (int i = 0; i < kScoreDigitCount; ++i) {
    //	scoreDigitSprites_[i]->SetTextureHandle(scoreSprite_->GetTextureHandle());
    //}
    //scoreSprite_->Draw();
    scoreUiSprite_->Draw();
    for (int i = 0; i < kScoreDigitCount; ++i) {
        scoreDigitSprites_[i]->Draw();
    }
    if (showSprite_) b_->Draw();

    engineCommon_->DrawOutlinePass();
    engineCommon_->PostDraw();
}