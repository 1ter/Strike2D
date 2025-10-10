#pragma once
#include "Common.h"
#include "Actor.h"

// Enemy (pig)
// - 스폰: 플레이어 기준 3시 방향
// - 이동: 한 방향 직진, 경계 닿으면 랜덤 새 방향
// - HP: 20 (머리 위 HP바 표시), 피격 시 깜빡임
// - 충돌: 플레이어 몸통과 닿으면 플레이어 즉사
// - 사격: 기존 탄 로직 재사용(주기적으로 발사)

class Enemy : public Actor
{
public:
    Enemy() = delete;
    Enemy(ResourceID InID) : Actor(InID) {}

    // 생명주기
    virtual void OnInitialize() override;
    virtual void OnTick(float InDeltaTime) override;
    virtual void OnRender(Gdiplus::Graphics* InGraphics) override;
    virtual void OnOverlap(Actor* InOther) override;

    // 전투 인터페이스
    void TakeDamage(int InDamage);  // 플레이어 검에 맞았을 때 호출(HP 감소 + 깜빡임)

    inline int GetHP() const { return HP; }
    inline bool IsDead() const { return HP <= 0; }

private:
    // 이동/사격 업데이트
    void UpdateMovement(float InDeltaTime);          // 직진 + 경계 충돌 시 랜덤 방향 전환
    void RenderHPBar(Gdiplus::Graphics* InGraphics); // 머리 위 HP바

private:

    int HP = 50;              // 적 체력
    float MoveSpeed = 120.0f; // 이동 속도
    float Scale = 2.05;       // 크기
     
    // 이동 상태
    float DirectionX = 1.0f;
    float DirectionY = 0.0f;

    // 사격
    float FireTimer = 0.0f;     // 남은 쿨다운 시간
    float FireInterval = 1.2f;  // 발사 주기(초) — 밸런싱 예정

    // UI(HP 바)
    const int BarWidth = 50;
    const int BarHeight = 5;
    const int BarOffsetY = 42;   // 머리 위 오프셋
};
