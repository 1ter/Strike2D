#include "Shield.h"
#include "GameManager.h"
#include "ResourceManager.h"
#include "Common.h"

void Shield::OnInitialize()
{
    // 방패 이미지 로드
    SetImage(ResourceManager::Get().GetImage(ResourceID::Shield));

    // 충돌 반경은 Player 크기에 맞춰 동기화
    CollisionRadius = static_cast<float>(GetSize()) * 0.5f;

    // 물리 컴포넌트 추가 (Circle, 방패 전용 레이어로 관리)
    PhysicsComponent* physicsComponent = new PhysicsComponent(this, CollisionType::Circle, PhysicsLayer::Player);
    physicsComponent->SetRadius(CollisionRadius);
    AddComponent(physicsComponent);
}

void Shield::OnTick(float InDeltaTime)
{
    // 가드 시간
    if (Guarding)
    {
        GuardTimer -= InDeltaTime;
        if (GuardTimer <= 0.0f)
        {
            Guarding = false;
            ScaleCurrent = 1.0f; // 원래 크기로 복귀
        }
        else
        {
            ScaleCurrent = 2.0f; // 가드 중일 때 크기 2배
        }
    }

    // 막기 성공 반짝 효과
    if (EffectTimer > 0.0f)
    {
        EffectTimer -= InDeltaTime;
        if (EffectTimer <= 0.0f)
        {
            AlphaCurrent = 0; // 효과 종료
        }
    }
}

void Shield::OnRender(Gdiplus::Graphics* InGraphics)
{
    if (!InGraphics || !GetImage())
    {
        return;
    }

    // 현재 좌표 (Player Position 기준)
    const PointF ShieldCenter = { GetPosition().X + OffsetBase.X, GetPosition().Y + OffsetBase.Y };

    // 현재 상태 백업
    Gdiplus::Matrix localTransform;
    InGraphics->GetTransform(&localTransform);

    // 방패 모양
    InGraphics->TranslateTransform(ShieldCenter.X, ShieldCenter.Y);
    InGraphics->RotateTransform(AngleDegree);
    InGraphics->TranslateTransform(-ShieldCenter.X, -ShieldCenter.Y);

    const float Width = GetSize() * BaseScale * ScaleCurrent;
    const float Height = GetSize() * BaseScale * ScaleCurrent;
    // DrawImage가 좌상단 기준이기 때문에 2로 나눠서 중심으로 맞춤
    const float DrawX = ShieldCenter.X - Width * 0.5f; 
    const float DrawY = ShieldCenter.Y - Height * 0.5f;

    // PNG 렌더
    InGraphics->DrawImage(GetImage(),
        static_cast<int>(DrawX),
        static_cast<int>(DrawY),
        static_cast<int>(Width),
        static_cast<int>(Height));

    // 막기 성공 효과 (투명도 반짝)
    if (AlphaCurrent > 0)
    {
        Gdiplus::SolidBrush effectBrush(Gdiplus::Color(AlphaCurrent, 0, 200, 255));
        InGraphics->FillEllipse(&effectBrush,
            static_cast<int>(DrawX),
            static_cast<int>(DrawY),
            static_cast<int>(Width),
            static_cast<int>(Height));
    }

    // 원래 변환 상태 복구
    InGraphics->SetTransform(&localTransform);
}

// 가드 2배 크기로
void Shield::StartGuard()
{
    Guarding = true;
    GuardTimer = GuardDuration;
    ScaleCurrent = 2.0f; 
}

// 반짝 효과 투명도
void Shield::TriggerBlockEffect()
{
    EffectTimer = EffectDuration;
    AlphaCurrent = 192; 
}
