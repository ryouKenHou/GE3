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
	std::unique_ptr<Model> enemyBulletModel_;
    std::unique_ptr<Object3D> a_;
    std::unique_ptr<Object3D> a2_;
    std::unique_ptr<Sprite> b_;
    std::unique_ptr<Model> ball_;

    std::unique_ptr<Sprite> gameOverSprite_;
    std::unique_ptr<Sprite> scoreSprite_;
    std::unique_ptr<Sprite> scoreUiSprite_;

    std::chrono::steady_clock::time_point lastFrameTime_;
    float deltaTime_ = 0.0f;

	bool cameraFollowPlayer_ = true;

	EnemySpawner enemySpawner_;

    // sprite for score
    Transform transformScoreSprite_{ {1.0f,1.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,0.0f} };
    Transform uvTransformScoreSprite_{ {1.0f,1.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,0.0f} };

    Transform transformScoreUiSprite_{ {1.0f,1.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,0.0f} };
    Transform uvTransformScoreUiSprite_{ {1.0f,1.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,0.0f} };
    Vector3 defaultScoreSpriteTranslation_{ 0.0f, 640.0f, 0.0f };
    Vector3 gameOverSpriteTranslation_{ 400.0f, 180.0f, 0.0f };

    // 4-digit score display. Each digit is a separate Sprite instance using the
    // same digit sprite sheet as scoreSprite_; only the UV transform's
    // translation.x differs (0.1f per digit, as in uvTransformScoreSprite_).
    static constexpr int kScoreDigitCount = 4;
    int score_ = 0;
    float timer_ = 0.f;
    std::unique_ptr<Sprite> scoreDigitSprites_[kScoreDigitCount];
    Transform scoreDigitTransforms_[kScoreDigitCount];
    Transform scoreDigitUvTransforms_[kScoreDigitCount];

    // Countdown showing seconds remaining before the map auto-switches.
    // Reuses the exact same digit-sheet sprite approach as the score digits:
    // each digit is its own Sprite sharing scoreSprite_'s texture, with
    // uvTransform.translation.x = digitValue * 0.1f selecting the glyph.
    std::unique_ptr<Sprite> countdownDigitSprites_;
    Transform countdownDigitTransforms_;
    Transform countdownDigitUvTransforms_;
    Vector3 countdownBaseTranslation_{ 620.0f, 10.0f, 0.0f }; // tune position on screen

    Transform transformSpriteGameOver_{ {1.0f,1.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,0.0f} };

	bool gameOver_ = false;
    float gameOverTimer_ = 0.0f;
    static constexpr float kGameOverInputDelay = 0.5f; // seconds before reset click is accepted

	Player* player_ = nullptr;
};