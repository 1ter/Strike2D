#include "Bomb.h"
#include "GameManager.h"
#include "Common.h"


void Bomb::OnInitialize()
{
	PhysicsComponent* physicsComponent = new PhysicsComponent(this, CollisionType::Circle, PhysicsLayer::Bomb);
	physicsComponent->SetRadius(static_cast<float>(Size) * 0.5f);      // 원 반경 = 스프라이트 절반
	AddComponent(physicsComponent);
}

void Bomb::OnTick(float InDeltaTime)
{
	Actor::OnTick(InDeltaTime); //  공통(깜빡임/컴포넌트) 처리

    Position.X += DirectionX * Speed * InDeltaTime;
    Position.Y += DirectionY * Speed * InDeltaTime;

    // 수명 감소
    Lifetime -= InDeltaTime;

    // 경계 이탈 시 소멸 
    const float Margin = static_cast<float>(Size);  // 살짝 여유를 두고 화면 밖이면 소멸
    const float Left = -Margin;
    const float Right = static_cast<float>(GameManager::ScreenWidth) + Margin;
    const float Top = -Margin;
    const float Bottom = static_cast<float>(GameManager::ScreenHeight) + Margin;

    const bool IsOutOfBounds =
        (Position.X < Left) || (Position.X > Right) ||
        (Position.Y < Top) || (Position.Y > Bottom);

    if (IsOutOfBounds || (Lifetime <= 0.0f))
    {
        DestroyActor();
        return;
    }
}

void Bomb::OnOverlap(Actor* InOther)
{
    if (!InOther || InOther == this)
    {
        return;
    }

	DestroyActor();
}

