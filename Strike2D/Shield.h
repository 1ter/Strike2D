#pragma once
#include "Actor.h"
#include "Common.h"

// Shield: 방패 전담 클래스
// - Player에 붙어서 렌더/충돌 담당
// - PNG 좌우반전은 Player의 전역 플립으로만 처리
// - 충돌 판정: 원형, Player 위치와 동기화 (가드 중일 때만 활성)
// - 가드 효과: 
//    Z 누르면 → 크기 2배
//    탄 막기 성공 시 → 투명도 반짝 효과

class Shield : public Actor
{
public:
    Shield() = delete;
    Shield(ResourceID InID) : Actor(InID) {}
    virtual ~Shield() = default;

    virtual void OnInitialize() override;
    virtual void OnTick(float InDeltaTime) override;
    virtual void OnRender(Gdiplus::Graphics* InGraphics) override;

    // 가드 발동 (Z 키 입력 시)
    void StartGuard();

    // 막기 성공 효과
    void TriggerBlockEffect();

    // 상태 확인
    inline bool IsGuarding() const { return Guarding; }

private:
    // 상태
    bool Guarding = false;
    float GuardTimer = 0.0f;
    const float GuardDuration = 0.5f;

    // 막기 성공 이펙트
    float EffectTimer = 0.0f;
    const float EffectDuration = 0.2f;
    BYTE AlphaCurrent = 0;

    // 비주얼
    float ScaleCurrent = 1.0f;               // 기본=1.0, 가드=2.0
    PointF OffsetBase = { -35.0f, 15.0f };
    float  AngleDegree = -12.0f;
    float  BaseScale = 0.9f;                 // 캐릭터 대비 방패 기본 크기

    // 충돌 반경
    float CollisionRadius = 0.0f;
};
