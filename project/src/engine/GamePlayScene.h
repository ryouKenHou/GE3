#pragma once

#include "BaseScene.h"
#include "EngineCommon.h"
#include "Object3D.hpp"
#include "Sprite.h"
#include "particleManager.h"
#include "GameObjectManager.h"
#include "Player.h"
#include "EnemySpawner.h"
#include <memory>
#include <chrono>

class GamePlayScene : public BaseScene {
public:
    void Initialize(EngineCommon* engineCommon, SceneManager* sceneManager) override;
    void Finalize() override;
    void Update() override;
    void Draw() override;

private:
    EngineCommon* engineCommon_ = nullptr;
    SceneManager* sceneManager_ = nullptr;
    SpriteCommon* spriteCommon_ = nullptr;

    int32_t kClientWidth_ = 0;
    int32_t kClientHeight_ = 0;

    std::unique_ptr<DebugCamera> debugCamera_;

    Transform transformball_{ {1.0f,1.0f,1.0f}, {0.0f,3.0f,0.0f}, {0.0f,0.0f,0.0f} };
    Transform transformSprite_{ {1.0f,1.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,0.0f} };

    Transform uvTransformBall_{ {1.0f,1.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,0.0f} };
    Transform uvTransformSprite_{ {1.0f,1.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,0.0f} };

	Vector3 CameraFollowOffset_{ 0.0f, 15.0f, -15.0f };

    bool showPlane_ = false;
    bool showPlane2_ = false;    
    bool showSprite_ = false;
    bool showBall_ = false;

    int frameCount_ = 0;

    std::unique_ptr<Model> model_;
	std::unique_ptr<Model> playerModel_;
	std::unique_ptr<Model> swordModel_;
	std::unique_ptr<Model> skyDomeModel_;
    std::unique_ptr<Model> enemyModel_;
	std::unique_ptr<Model> backGroundModel_;
    std::unique_ptr<Object3D> a_;
    std::unique_ptr<Object3D> a2_;
    std::unique_ptr<Sprite> b_;
    std::unique_ptr<Model> ball_;

    std::chrono::steady_clock::time_point lastFrameTime_;
    float deltaTime_ = 0.0f;

	bool cameraFollowPlayer_ = true;

	EnemySpawner enemySpawner_;
};