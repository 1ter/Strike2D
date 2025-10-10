#pragma once
#include <unordered_map>
#include "enums.h"
#include "Actor.h"
#include "Sword.h"
#include "Shield.h"

// Player:
// - 이동: 방향키(상/하/좌/우)
// - 좌우 반전: FlipX = +1 / -1
// - 공격: X  
// - 가드: Z  
// - ST: 자연 회복
// - UI: HP/ST 바

class Player : public Actor
{
public:
    Player() = delete;
    Player(ResourceID InID) : Actor(InID) {}
    virtual ~Player() = default;

    virtual void OnInitialize() override;
    virtual void OnDestroy() override;
    virtual void OnTick(float InDeltaTime) override;
    virtual void OnRender(Gdiplus::Graphics* InGraphics) override;
    virtual void OnOverlap(Actor* InOther) override;

    // 입력
    void HandleKeyState(WPARAM InKey, bool InIsPressed);

    // 전투/피격
    void TakeDamage(int InDamage);

    // 조회 / 설정
    inline float GetSpeed() const { return Speed; }
    inline float GetStamina() const { return Stamina; }
    inline float GetMaxStamina() const { return MaxStamina; }
    inline int GetAttackPower() const { return 1; } // 플레이어 기본 공격력
    inline Sword* GetSword() const { return SwordActor; }

    inline void  SetSpeed(float InSpeed) { Speed = InSpeed; }


private:
    // 내부 업데이트
    void UpdateMovement(float InDeltaTime); // 이동 처리
    void UpdateFacing();                    // ←/→ 입력으로 좌우반전(FlipX) 갱신
    void UpdateStamina(float InDeltaTime);
    void RenderUI(Gdiplus::Graphics* InGraphics);


private:
    // 이동
    float Speed = 200.0f;

    // 입력 상태
    std::unordered_map<InputDirection, bool> KeyDownMap;

    // 좌우 반전 상태
    int FlipX = +1;   // +1: 오른쪽, -1: 왼쪽

    // 스태미너
    float Stamina = 100.0f;
    float MaxStamina = 100.0f;
    const int GuardCost = 25;                  // 가드 발동 시 소모(ST)
    const float StaminaRegenPerSecond = 5.0f;  // 비가드 시 초당 회복량

    // 장비
    Sword* SwordActor = nullptr;  
    Shield* ShieldActor = nullptr;  

    // UI
    const int BarWidth = 80;
    const int BarHeight = 6;
    const int HpOffsetY = 40;  // HP 바 오프셋
    const int StOffsetY = 50;  // ST 바 오프셋
};
