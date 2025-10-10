#include "BombSpawner.h"
#include "Factory.h"
#include "Bomb.h"
#include "Enemy.h"
#include "GameManager.h"
#include <cmath>
#include <random>

void BombSpawner::OnInitialize()
{
    SetPosition(0, -100); // 화면 밖에 위치 설정

    TimeSinceLastSpawn = 0.0f;
    HasInitialDelayPassed = false;
}

void BombSpawner::OnTick(float deltaTime)
{
    Actor::OnTick(deltaTime); // 부모 클래스의 OnTick 호출

    // 스폰 기준 위치 -> 적
    const float SpawnBaseX = (OwnerEnemy != nullptr) ? OwnerEnemy->GetPosition().X : GetPosition().X;
    const float SpawnBaseY = (OwnerEnemy != nullptr) ? OwnerEnemy->GetPosition().Y : GetPosition().Y;

    // 경과 시간 업데이트
    TimeSinceLastSpawn += deltaTime;

    // 초기 지연 시간이 지났는지 확인 
    if (!HasInitialDelayPassed)
    {
        if (TimeSinceLastSpawn > InitialDelay)
        {
            HasInitialDelayPassed = true;
            TimeSinceLastSpawn = 0.0f; // 타이머 리셋
        }
        return; // 초기 지연 시간이 지나지 않았으면 여기서 종료
    }

    // 초기 지연 시간이 지난 후의 폭탄 생성 로직
    if (TimeSinceLastSpawn > SpawnInterval)
    {
        const float BombSpeed = 120.0f;     // 폭탄 속도
        const int BombsPerShot = 10;        // 한 번에 몇 발 쏠지

        static std::mt19937 Random{ std::random_device{}() };
        static std::uniform_real_distribution<float> Dist(0.0f, 6.28318530718f); // 2파이 360도

        for (int i = 0; i < BombsPerShot; i++)
        {
            const float AngleRadians = Dist(Random);
            const float DirectionX = std::cos(AngleRadians);
            const float DirectionY = std::sin(AngleRadians);

        // 폭탄 생성
        Bomb* bomb = Factory::Get().SpawnActor<Bomb>(ResourceID::Bomb, RenderLayer::Bomb);
        bomb->SetPosition(SpawnBaseX, SpawnBaseY);
        // 폭탄 이동
        bomb->SetDirection(DirectionX, DirectionY);
        bomb->SetSpeed(BombSpeed);
        // 폭탄 크기
        bomb->SetSize(static_cast<int>(GameManager::ActorDefaultSize * 0.6f));
        }

        // 타이머 리셋 (다음 스폰 간격을 위해)
        TimeSinceLastSpawn -= SpawnInterval;
    }
}
