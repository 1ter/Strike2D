#pragma once
#include "Actor.h"
#include "Enemy.h" 

class BombSpawner : public Actor
{
public:
	BombSpawner() = delete;
	BombSpawner(ResourceID resourceId) : Actor(resourceId) {};

	virtual void OnInitialize() override;
	virtual void OnTick(float deltaTime) override;

	void SetOwnerEnemy(Enemy* InEnemy) { OwnerEnemy = InEnemy; }

private:
	float InitialDelay = 0.0f;			// 초기 폭탄 생성 지연 시간
	float SpawnInterval = 1.5f;			// 초당 폭탄 생성 간격
	bool HasInitialDelayPassed = false;	// 초기 지연 시간이 지났는지 여부
	float TimeSinceLastSpawn = 0.0f;	// 마지막 폭탄 생성 이후 경과 시간

	Enemy* OwnerEnemy = nullptr;        // 적 참조
};

