#include "Enemy.h"
#include "GameManager.h"
#include "Factory.h"
#include "Common.h"
#include <random>

// 난수 각도 생성
static float RandomAngleRad()
{
    static std::mt19937 RandomGenerator{ std::random_device{}() };
    static std::uniform_real_distribution<float> Dist(0.0f, 6.28318530718f); // 0, 2π
    return Dist(RandomGenerator);
}

static void Normalize(float& x, float& y)
{
    const float Length = std::sqrt(x * x + y * y);
    if (Length > 0.0001f)
    {
        x /= Length;
        y /= Length;
    }
}

// 생명
void Enemy::OnInitialize()
{
    SetSize(static_cast<int>(GameManager::ActorDefaultSize * Scale));

    // 충돌 컴포넌트(원형, Enemy 레이어)
    PhysicsComponent* physicscomponent = new PhysicsComponent(this, CollisionType::Circle, PhysicsLayer::Enemy);
    physicscomponent->SetRadius(static_cast<float>(Size) * 0.5f);
    AddComponent(physicscomponent);

    // 이동 초기 방향(기본 +X)
    DirectionX = 1.0f; 
    DirectionY = 0.0f;
    // 체력 초기화
    SetMaxHP(50);          
    SetHP(GetMaxHP());
}

void Enemy::OnTick(float InDeltaTime)
{
    Actor::OnTick(InDeltaTime);
    UpdateMovement(InDeltaTime);
}

void Enemy::OnRender(Gdiplus::Graphics* InGraphics)
{
    if (!InGraphics) return;

    // 본체 이미지
    Actor::OnRender(InGraphics);

    // HP 바
    RenderHPBar(InGraphics);
}

// 플레이어 몸통과 닿으면 플레이어 즉사
void Enemy::OnOverlap(Actor* InOther)
{
    if (!InOther)
        return;
    GameManager::Get().SetGameState(GameState::GameOver);
}

// 외부에서(플레이어 검 피격 등) 호출
void Enemy::TakeDamage(int InDamage)
{
    HP -= InDamage;
    if (HP < 0) 
        HP = 0;

    StartBlink(); // 피격 깜빡임

    if (HP <= 0)
    {
        // 적이 죽으면 게임 클리어
        GameManager::Get().SetGameState(GameState::Clear);
        DestroyActor(); // 제거
    }
}

// 업데이트
void Enemy::UpdateMovement(float InDeltaTime)
{
    // 직진 이동
    Position.X += DirectionX * MoveSpeed * InDeltaTime;
    Position.Y += DirectionY * MoveSpeed * InDeltaTime;

    // 경계 체크(피벗 고려: Actor 기본 Pivot=(0.5,0.5))
    const float Left = Size * Pivot.X;
    const float Right = GameManager::ScreenWidth - Size * (1.0f - Pivot.X);
    const float Top = Size * Pivot.Y;
    const float Bottom = GameManager::ScreenHeight - Size * (1.0f - Pivot.Y);

    bool HitBoundary = false;

    if (Position.X < Left) 
    { 
        Position.X = Left;  
        HitBoundary = true;
    }
    if (Position.X > Right)
    {
        Position.X = Right;
        HitBoundary = true; 
    }
    if (Position.Y < Top)
    {
        Position.Y = Top;
        HitBoundary = true;
    }
    if (Position.Y > Bottom)
    { 
        Position.Y = Bottom;
        HitBoundary = true; 
    }

    if (HitBoundary)
    {
        // 랜덤으로 다른 방향
        float Ang = RandomAngleRad();
        DirectionX = std::cos(Ang);
        DirectionY = std::sin(Ang);
        Normalize(DirectionX, DirectionY);
    }
}

// HP UI
void Enemy::RenderHPBar(Gdiplus::Graphics* InGraphics)
{
    // 머리 위 HP 바 (현재 HP/최대 20)
    const int MaxHpForBar = GetMaxHP();
    const int Clamped = std::clamp(GetHP(), 0, MaxHpForBar);
    const float Ratio = (MaxHpForBar > 0) ? (Clamped / static_cast<float>(MaxHpForBar)) : 0.0f;
    const int Fill = static_cast<int>(BarWidth * Ratio);

    // 바 좌상단
    const int x = static_cast<int>(Position.X - BarWidth / 2);
    const int y = static_cast<int>(Position.Y - BarOffsetY);

    Gdiplus::SolidBrush Back(Gdiplus::Color(160, 30, 30, 30));
    Gdiplus::SolidBrush Front(Gdiplus::Color(255, 0, 220, 80));
    InGraphics->FillRectangle(&Back, x, y, BarWidth, BarHeight);
    InGraphics->FillRectangle(&Front, x, y, Fill, BarHeight);
}
