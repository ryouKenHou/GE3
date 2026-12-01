#include "Bullet.h"

void Bullet::Setup(const Vector3& position, const Vector3& direction, float rotationY, float speed, float lifeTime) {
	direction_ = direction.Normalized();
	speed_ = speed;
	lifeTime_ = lifeTime;
	aliveTime_ = 0.0f;

	SetPosition(position);
	SetRotation({ 0.0f, rotationY, 0.0f });
	SetScale({ 0.2f, 0.2f, 0.2f });
}

void Bullet::Update(float deltaTime) {
	SetPosition(GetPosition() + direction_ * (speed_ * deltaTime));

	aliveTime_ += deltaTime;
	if (aliveTime_ >= lifeTime_) {
		Destroy();
	}
}