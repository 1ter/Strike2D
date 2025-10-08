#pragma once
#include "Actor.h"
#include "Common.h"

// Sword: 검 전담 클래스
// - Sword 좌우반전 Facing(+1 / -1) 값으로 각도와 충돌 계산
// - StartSwing() → 0.2초 동안 스윙 각도 
// - OnTick: 스윙 타이머 관리 + 충돌 영역 업데이트
// - OnRender: 검 이미지 피벗 기준 회전 렌더

class Sword : public Actor
{
public:
    Sword() = delete;
    Sword(ResourceID InID) : Actor(InID) {}
    virtual ~Sword() = default;

    virtual void OnInitialize() override;
    virtual void OnTick(float InDeltaTime) override;
    virtual void OnRender(Gdiplus::Graphics* InGraphics) override;

    // 공격 시작
    void StartSwing();

    // 현재 스윙 여부
    inline bool IsSwinging() const { return Swinging; }
    // Player에서 좌우 상태 전달
    inline void SetFacing(int InFlipX) { Facing = (InFlipX >= 0) ? +1 : -1; }

private:
    // 상태
    bool Swinging = false;
    float SwingTimer = 0.0f;
    const float SwingDuration = 0.2f;

    // 각도 (우향 기준)
    float SwordAngle = 0.0f;              // 현재 각도
    const float StartDegree = 0.0f;      // 스윙 시작 각도 
    const float EndDegree = 90.0f;       // 스윙 종료 각도

    // 좌우 상태 (+1: 오른쪽, -1: 왼쪽)
    int Facing = +1;

    // 비주얼
    PointF OffsetBase = { 0.0f, 0.0f }; // 피벗(손잡이) 오프셋 (우향 기준)
    float BaseScale = 1.0f;               // 기본 스케일 (Player 기준 44px / 64px)

    // 충돌 판정
    float BladeLength = 120.0f;            // 칼날 길이
    float HitRadius = 15.0f;                // 칼끝 원 충돌 반경
}; 
