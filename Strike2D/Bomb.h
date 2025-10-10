#pragma once
#include "Actor.h"
#include "PhysicsComponent.h"

class Bomb : public Actor
{
public:
	Bomb() = delete;
	Bomb(ResourceID resourceId) : Actor(resourceId) {};

	virtual void OnInitialize() override;
	virtual void OnTick(float InDeltaTime) override;
	virtual void OnOverlap(Actor* InOther) override;

	void SetDirection(float InDirectionX, float InDirectionY) { DirectionX = InDirectionX; DirectionY = InDirectionY; }
	void SetSpeed(float InSpeed) { Speed = InSpeed; }

private:
	float DirectionX = 0.0f;
	float DirectionY = 0.0f;
	float Speed = 250.0f;    // 이동 속도
	float Lifetime = 10.0f;  // 폭탄의 수명(초 단위)
};