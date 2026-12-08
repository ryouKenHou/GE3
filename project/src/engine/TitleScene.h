#pragma once
#include <cstdint>
#include <memory>
#include "BaseScene.h"
#include "EngineCommon.h"
#include "Sprite.h"
#include "SpriteCommon.h"


class TitleScene : public BaseScene {
protected:
    static int a;
    Transform transformSprite_{ {1280.0f,720.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,0.0f} };
    EngineCommon* engineCommon_ = nullptr;
    std::unique_ptr<Sprite> b_;

    Transform uvTransformSprite_{ {1.0f,1.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,0.0f} };
    int32_t kClientWidth_ = 1280;
    int32_t kClientHeight_ = 720;
    std::unique_ptr<SpriteCommon> spriteCommon_;
	int timer_ = 0;
public:
    void Initialize(EngineCommon* engineCommon, SceneManager* sceneManager) override;
    void Finalize() override;
    void Update() override;
    void Draw() override;
};