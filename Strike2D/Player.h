#pragma once
#include <unordered_map>
#include "enums.h"
#include "Actor.h"

class Player : public Actor
{
public:
	Player() = delete;
	Player(ResourceID InID) : Actor(InID) {};

	virtual void OnInitialize() override;
	virtual void OnTick(float InDeltaTime) override;
	virtual void OnRender(Gdiplus::Graphics* InGraphics) override;
	virtual void OnOverlap(Actor* InOther) override;

	void HandleKeyState(WPARAM InKey, bool InIsPressed);

	inline float GetSpeed() const { return Speed; }
	inline void SetSpeed(float InSpeed) { Speed = InSpeed; }

private:
	// 플레이어의 이동 속도
	float Speed = 200.0f;

	// 플레이어 키 입력 상태
	std::unordered_map<InputDirection, bool> KeyWasPressedMap;
};



/*
9 / 30
Player 클래스 만들어보기
피봇 위치는 한가운데 (float2개)
이미지로 표시
키보드 입력으로 좌우 이동
플레이어가 화면을 벗어나지 않게 하기

9 / 30
1. 움직임이 순환되게 하기
2. 흐르는 배경 만들어보기
3. 플레이어의 움직이는 속도가 컴퓨터 성능에 영향이 없으려면 어떻게 해야하는가?(심화)
*/









