#include "EnemyBullet.h"

void EnemyBullet::Setup(const Vector3& position, const Vector3& direction, float speed, float lifeTime, float damage) {
	direction_ = direction.Normalized();
	speed_ = speed;
	lifeTime_ = lifeTime;
	aliveTime_ = 0.0f;
	damage_ = damage;

	collider_.radius = 0.3f;

	SetPosition(position);
	SetScale({ 0.3f, 0.3f, 0.3f });

	// Red ball model, as requested: tint the sphere model used for this bullet.
	SetColor({ 1.0f, 0.1f, 0.1f, 1.0f });

	EmitterParams trailParams;
	trailParams.spawnPositionJitter = { 0.3f, 0.3f, 0.3f };	
	trailParams.colorStart = { 0.9f, 0.1f, 0.1f, 1.0f };
	trailParams.colorEnd = { 0.9f, 0.1f, 1.0f, 0.0f };
	trailParams.velocityMin = { -0.15f, 0.15f, -0.15f };
	trailParams.velocityMax = { 0.15f, 0.25f, 0.15f };
	trailParams.lifeTimeMin = 0.35f;
	trailParams.lifeTimeMax = 0.7f;
	trailParams.scaleStartMin = 0.05f;
	trailParams.scaleStartMax = 0.35f;
	trailParams.emitRate = 80.0f;
	trailParams.colorVariance = 0.3f;

	model_->SetTexture("resources/1x1White.png");

	// Unique name per bullet instance -- use "this" pointer to avoid collisions.
	trail_.Attach(GetEngineCommon(), "bullet_trail_" + std::to_string(reinterpret_cast<uintptr_t>(this)), trailParams, 128);
}

void EnemyBullet::Update(float deltaTime) {
	SetPosition(GetPosition() + direction_ * (speed_ * deltaTime));
	trail_.SyncPosition(GetPosition());
	aliveTime_ += deltaTime;
	if (aliveTime_ >= lifeTime_) {
		Destroy();
	}


}
