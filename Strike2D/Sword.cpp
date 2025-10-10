#include "Sword.h"
#include "ResourceManager.h"
#include "PhysicsComponent.h"
#include <algorithm>
#include <cmath>

void Sword::OnInitialize()
{
    // 검 이미지 로드
    SetImage(ResourceManager::Get().GetImage(ResourceID::Sword));

    // 물리 컴포넌트: 칼끝 원형 충돌
    PhysicsComponent* physicsComponent = new PhysicsComponent(this, CollisionType::Circle, PhysicsLayer::Player);
    physicsComponent->SetRadius(HitRadius);
    AddComponent(physicsComponent);
}

void Sword::OnTick(float InDeltaTime)
{
    // 스윙 진행
    if (Swinging)
    {
        SwingTimer -= InDeltaTime;
        if (SwingTimer <= 0.0f)
        {
            Swinging = false;
            SwingTimer = 0.0f;
            SwordAngle = 0.0f;
        }
        else
        {
            // 전체 휘두르기 시간 중 얼마나 진행됐는지
            const float TimeRatio = 1.0f - (SwingTimer / SwingDuration); 
            const float Clamped = std::clamp(TimeRatio, 0.0f, 1.0f);
            // 휘두루는 모션 각도
            SwordAngle = StartDegree + (EndDegree - StartDegree) * Clamped;
        }
    }

    // 좌우 반전 
    const float PivotX = GetPosition().X + ((Facing == +1) ? OffsetBase.X : -OffsetBase.X);
    const float PivotY = GetPosition().Y + OffsetBase.Y;

    // 왼쪽 보고 휘두를 때 모션이 반대로
    const float WorldDegree = (Facing == +1) ? SwordAngle : (180.0f - SwordAngle);
    const float Radian = WorldDegree * (3.1415926535f / 180.0f);

    // 칼끝 좌표
    const float BladeX = PivotX + std::cos(Radian) * BladeLength;
    const float BladeY = PivotY + std::sin(Radian) * BladeLength;

    // 충돌 중심을 칼끝으로 갱신
    SetPosition(BladeX, BladeY);
}

void Sword::OnRender(Gdiplus::Graphics* InGraphics)
{
    if (!InGraphics || !GetImage())
    {
        return;
    }

    // 칼끝이 현재 Actor Position이므로, 칼끝에서 손잡이로 되돌아가기
    const float WorldDegree = (Facing == +1) ? SwordAngle : (180.0f - SwordAngle);
    const float TiltDegree = 15.0f;  // 기울임 각도
    const float Radian = WorldDegree * (3.1415926535f / 180.0f);

    const float PivotX = GetPosition().X - std::cos(Radian) * BladeLength;
    const float PivotY = GetPosition().Y - std::sin(Radian) * BladeLength;

    const float Width = static_cast<float>(GetSize()) * BaseScale;
    const float Height = static_cast<float>(GetSize()) * BaseScale;
    const float DrawX = PivotX - Width * 0.0f;
    const float DrawY = PivotY - Height * 0.55f;

    Gdiplus::Matrix oldTransform;
    InGraphics->GetTransform(&oldTransform);

    InGraphics->TranslateTransform(PivotX, PivotY);
    InGraphics->RotateTransform(SwordAngle + TiltDegree);
    InGraphics->TranslateTransform(-PivotX, -PivotY);

    InGraphics->DrawImage(
        GetImage(),
        static_cast<int>(DrawX),
        static_cast<int>(DrawY),
        static_cast<int>(Width),
        static_cast<int>(Height)
    );

    InGraphics->SetTransform(&oldTransform);
}

void Sword::StartSwing()
{
    if (!Swinging)
    {
        Swinging = true;
        SwingTimer = SwingDuration;
    }
}
