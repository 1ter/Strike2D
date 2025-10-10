#include "Player.h"
#include "Enemy.h"
#include "Common.h"
#include "GameManager.h"
#include "ResourceManager.h"
#include "Sword.h"
#include "Shield.h"

void Player::OnInitialize()
{
    // 시작 위치
    Position.X = 300.0f;
    Position.Y = 700.0f;

    // 입력 초기화
    KeyDownMap[InputDirection::Up] = false;
    KeyDownMap[InputDirection::Down] = false;
    KeyDownMap[InputDirection::Left] = false;
    KeyDownMap[InputDirection::Right] = false;

    // HP / ST
    SetMaxHP(5);
    SetHP(GetMaxHP());
    Stamina = MaxStamina;

    // 좌우 방향
    FlipX = +1;

    // 본체 물리(원형)
    PhysicsComponent* PhysicsComp = new PhysicsComponent(this, CollisionType::Circle, PhysicsLayer::Player);
    PhysicsComp->SetRadius(static_cast<float>(Size) * 0.5f);
    AddComponent(PhysicsComp);

    // 장비 생성 및 초기화
    ShieldActor = new Shield(ResourceID::Shield);
    ShieldActor->SetSize(Size);
    ShieldActor->SetRenderLayer(RenderLayer::Player);
    ShieldActor->OnInitialize();

    SwordActor = new Sword(ResourceID::Sword);
    SwordActor->SetSize(Size);
    SwordActor->SetRenderLayer(RenderLayer::Player);
    SwordActor->OnInitialize();
}

void Player::OnDestroy()
{
    // 장비 정리
    if (SwordActor)
    {
        SwordActor->OnDestroy();
        delete SwordActor;
        SwordActor = nullptr;
    }
    if (ShieldActor)
    {
        ShieldActor->OnDestroy();
        delete ShieldActor;
        ShieldActor = nullptr;
    }
 
    Actor::OnDestroy();
}

// 이동, 스태미너, 검/방패 위치 동기화
void Player::OnTick(float InDeltaTime)
{
    Actor::OnTick(InDeltaTime);
    UpdateMovement(InDeltaTime);
    UpdateFacing();
    UpdateStamina(InDeltaTime);

    // 방패,검 위치 갱신
    if (ShieldActor)
    {
        ShieldActor->SetPosition(Position.X, Position.Y);
        ShieldActor->OnTick(InDeltaTime);
    }
    if (SwordActor)
    {
        SwordActor->SetPosition(Position.X, Position.Y); // 몸 위치 전달
        SwordActor->SetFacing(FlipX);                    // 좌/우 전달
        SwordActor->OnTick(InDeltaTime);
    }
}

void Player::OnRender(Gdiplus::Graphics* InGraphics)
{
    if (!InGraphics) 
        return;

    // 좌우 반전(FlipX)
    Gdiplus::Matrix OuterOld;
    InGraphics->GetTransform(&OuterOld);

    if (FlipX == -1) // 왼쪽으로 반전
    {
        InGraphics->TranslateTransform(Position.X, Position.Y);
        InGraphics->ScaleTransform(-1.0f, 1.0f);
        InGraphics->TranslateTransform(-Position.X, -Position.Y);
    }

    // 본체(캐릭터) 렌더
    Actor::OnRender(InGraphics);

    // 방패, 검 랜더
    if (ShieldActor) 
    {
        ShieldActor->OnRender(InGraphics);
    }
    if (SwordActor)  
    { 
        SwordActor->OnRender(InGraphics);
    }

    // HP,ST UI
    RenderUI(InGraphics);

    // 변환 복원
    InGraphics->SetTransform(&OuterOld);
}

// 충돌 처리: 방패로 막으면 무효, 아니면 데미지, 적 충돌 게임오버
void Player::OnOverlap(Actor* InOther)
{
    if (!InOther || InOther == this) 
    { 
        return;
    }

    PhysicsComponent* OtherPhysics = InOther->GetComponent<PhysicsComponent>();
    PhysicsLayer OtherLayer = PhysicsLayer::None;

    if (OtherPhysics)
    {
        OtherLayer = OtherPhysics->GetLayer();
    }

    // 폭탄과 충돌
    if (OtherLayer == PhysicsLayer::Bomb)
    {
        // 방패 가드 중이면 방어 성공 처리
        if (ShieldActor && ShieldActor->IsGuarding())
        {
            ShieldActor->TriggerBlockEffect(); // 반짝 효과
            InOther->DestroyActor();           // 탄 소멸
        }
        else
        {
            TakeDamage(1);                     // 피해 1
            InOther->DestroyActor();           // 충돌 대상 제거
        }
        return;
    }

    // 적 본체와 충돌 → 게임 오버
    if (OtherLayer == PhysicsLayer::Enemy)
    {
        GameManager::Get().SetGameState(GameState::GameOver);
        return;
    }
}

void Player::HandleKeyState(WPARAM InKey, bool InIsPressed)
{
    // 방향키
    if (InKey == VK_LEFT || InKey == VK_RIGHT || InKey == VK_UP || InKey == VK_DOWN)
    {
        KeyDownMap[static_cast<InputDirection>(InKey)] = InIsPressed;
        return;
    }

    // 공격(X)
    if (InKey == 'X')
    {
        if (InIsPressed && SwordActor)
        {
            SwordActor->StartSwing();
        }
        return;
    }

    // 가드(Z) 0.2초 일회성, ST 소모
    if (InKey == 'Z')
    {
        if (InIsPressed && ShieldActor && Stamina >= GuardCost)
        {
            ShieldActor->StartGuard();
            Stamina -= static_cast<float>(GuardCost);
            if (Stamina < 0.0f) 
            { 
                Stamina = 0.0f;
            }
        }
        return;
    }
}

// 이동 처리
void Player::UpdateMovement(float InDeltaTime)
{
    float DeltaX = 0.0f, DeltaY = 0.0f;

    if (KeyDownMap[InputDirection::Left])  
    { 
        DeltaX -= 1.0f;
    }
    if (KeyDownMap[InputDirection::Right]) 
    { 
        DeltaX += 1.0f;
    }
    if (KeyDownMap[InputDirection::Up])    
    { 
        DeltaY -= 1.0f;
    }
    if (KeyDownMap[InputDirection::Down])  
    { 
        DeltaY += 1.0f;
    }
    
    // 대각선 이동시 속도 보정
    if (DeltaX != 0.0f || DeltaY != 0.0f)
    {
        const float Length = std::sqrt(DeltaX * DeltaX + DeltaY * DeltaY);
        if (Length > 0.0f) 
        { 
            DeltaX /= Length;
            DeltaY /= Length; 
        }
    }
    Position.X += DeltaX * Speed * InDeltaTime;
    Position.Y += DeltaY * Speed * InDeltaTime;

    // 화면 경계 클램프
    const float Left = Size * Pivot.X;
    const float Right = GameManager::ScreenWidth - Size * (1.0f - Pivot.X);
    const float Top = Size * Pivot.Y;
    const float Bottom = GameManager::ScreenHeight - Size * (1.0f - Pivot.Y);

    if (Position.X < Left)
    {
        Position.X = Left;
    }
    if (Position.X > Right)  
    {
        Position.X = Right;
    }
    if (Position.Y < Top)  
    {
        Position.Y = Top;
    }
    if (Position.Y > Bottom) 
    { 
        Position.Y = Bottom;
    }
}

// 좌우 방향 전환
void Player::UpdateFacing()
{
    if (KeyDownMap[InputDirection::Left]) 
    {
        FlipX = -1;
    }
    if (KeyDownMap[InputDirection::Right])
    {
        FlipX = +1;
    }
}

// 스태미너 회복
void Player::UpdateStamina(float InDeltaTime)
{
    // 방패가 가드 중이 아닐 때만 자연 회복
    const bool GuardingNow = (ShieldActor && ShieldActor->IsGuarding());
    if (!GuardingNow && Stamina < MaxStamina)
    {
        Stamina += StaminaRegenPerSecond * InDeltaTime;

        if (Stamina > MaxStamina) 
        { 
            Stamina = MaxStamina;
        }
    }
}

// 피격 처리: HP 감소 및 깜빡임
void Player::TakeDamage(int InDamage)
{
    SetHP(GetHP() - InDamage);
    StartBlink();
    // 사망시 게임오버
    if (!IsAlive())
    {
        GameManager::Get().SetGameState(GameState::GameOver);
    }
}

// HP,ST UI 
void Player::RenderUI(Gdiplus::Graphics* InGraphics)
{
    if (!InGraphics)
    {
        return;
    }

    // HP 바
    Gdiplus::SolidBrush HpBackBrush(Gdiplus::Color(128, 50, 0, 0));
    Gdiplus::SolidBrush HpFrontBrush(Gdiplus::Color(255, 255, 0, 0));

    const int MaxHpForBar = GetMaxHP();
    const float HpRatio = (MaxHpForBar > 0) ? static_cast<float>(std::clamp(GetHP(), 0, MaxHpForBar)) / MaxHpForBar : 0.0f;
    const int HpFill = static_cast<int>(BarWidth * HpRatio);

    InGraphics->FillRectangle(&HpBackBrush,
        static_cast<int>(Position.X - BarWidth / 2),
        static_cast<int>(Position.Y + HpOffsetY),
        BarWidth, BarHeight);

    InGraphics->FillRectangle(&HpFrontBrush,
        static_cast<int>(Position.X - BarWidth / 2),
        static_cast<int>(Position.Y + HpOffsetY),
        HpFill, BarHeight);

    // ST 바
    Gdiplus::SolidBrush StBackBrush(Gdiplus::Color(128, 0, 0, 50));
    Gdiplus::SolidBrush StFrontBrush(Gdiplus::Color(255, 0, 0, 255));

    const float StaminaRatio = (MaxStamina > 0.0f) ? (Stamina / MaxStamina) : 0.0f;
    const int StaminaFill = static_cast<int>(BarWidth * StaminaRatio);

    InGraphics->FillRectangle(&StBackBrush,
        static_cast<int>(Position.X - BarWidth / 2),
        static_cast<int>(Position.Y + StOffsetY),
        BarWidth, BarHeight);

    InGraphics->FillRectangle(&StFrontBrush,
        static_cast<int>(Position.X - BarWidth / 2),
        static_cast<int>(Position.Y + StOffsetY),
        StaminaFill, BarHeight);
}
