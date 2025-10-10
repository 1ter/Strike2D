#include "Common.h"
#include "GameManager.h"
#include "Background.h"
#include "Player.h"
#include "Enemy.h"
#include "Sword.h"
#include "ResourceManager.h"
#include "Factory.h"
#include "BombSpawner.h"

void GameManager::Initialize()
{
    BackBuffer = new Gdiplus::Bitmap(
        GameManager::ScreenWidth, GameManager::ScreenHeight, PixelFormat32bppARGB);
    BackBufferGraphics = Gdiplus::Graphics::FromImage(BackBuffer);
    if (!BackBufferGraphics)
    {
        // 혹시 안만들어졌을 때를 대비한 에러 출력
        MessageBox(hMainWindow, L"백 버퍼 그래픽스 생성 실패", L"오류", MB_OK | MB_ICONERROR);
    }

    //초기 스폰
    SpawnInitialActors();

    // 스포너에 적 주입해서 위치 동기화
    if (Spawner && MainEnemy) 
    {
        // BombSpawner가 적 위치에서 링샷 수행
        Spawner->SetOwnerEnemy(static_cast<Enemy*>(MainEnemy)); 
    }

}

void GameManager::Destroy()
{
    PhysicsComponents.clear(); // 물리 컴포넌트 리스트 초기화
    for (auto pair : Actors)
    {
        for (Actor* actor : pair.second)
        {
            actor->OnDestroy();
            delete actor;
        }
        pair.second.clear();
    }
    Actors.clear();

    delete BackBufferGraphics;
    BackBufferGraphics = nullptr;
    delete BackBuffer;
    BackBuffer = nullptr;

    Spawner = nullptr;
    MainPlayer = nullptr;
    MainEnemy = nullptr; 
}

void GameManager::Tick(float InDeltaTime)
{
    if (State == GameState::Playing)
    {
        for (const auto& pair : Actors)
        {
            for (Actor* actor : pair.second)
            {
                actor->OnTick(InDeltaTime);
            }
        }
        ProcessCollisions();    // 충돌 처리
        ProcessPendingDestroyActors();  // 삭제 예정인 액터들을 모두 삭제
    }
}

void GameManager::Render()
{
    if (BackBufferGraphics)   // g_BackBufferGraphics 필수
    {
        BackBufferGraphics->Clear(Gdiplus::Color(255, 0, 0, 0));

        for (const auto& pair : Actors)
        {
            for (Actor* actor : pair.second)
            {
                actor->OnRender(BackBufferGraphics);
            }
        }

        // 11시 글씨
        Gdiplus::FontFamily fontFamily(L"Segoe UI");
        Gdiplus::Font font(&fontFamily, 18, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush brush(Gdiplus::Color(255, 0, 0, 0)); 

        Gdiplus::StringFormat format;
        format.SetAlignment(Gdiplus::StringAlignmentNear);      
        format.SetLineAlignment(Gdiplus::StringAlignmentNear); 

        const float MarginX = 15.0f;  
        const float MarginY = 15.0f; 

        Gdiplus::RectF rect(
            MarginX,
            MarginY,
            static_cast<Gdiplus::REAL>(ScreenWidth) - MarginX * 2,
            static_cast<Gdiplus::REAL>(ScreenHeight) - MarginY * 2
        );

        const wchar_t* Text = L"X : 공격     Z : 가드";
        BackBufferGraphics->DrawString(Text, -1, &font, rect, &format, &brush);
    
        // 상태 메시지 오버레이
        RenderStateMessage();
    }
}

void GameManager::HandleKeyState(WPARAM InKey, bool InIsPressed)
{
    if ((State == GameState::GameOver || State == GameState::Clear) && InIsPressed && InKey == 'X')
    {
        ResetGame();
        return;
    }

    // 진행 중일 때만 플레이어로 입력 전달
    if (State == GameState::Playing && MainPlayer)
    {
        MainPlayer->HandleKeyState(InKey, InIsPressed);
    }
}

void GameManager::RegistActor(RenderLayer InLayer, Actor* InActor)
{
    if (InActor)
    {
        Actors[InLayer].insert(InActor);

        PhysicsComponent* physicsComponent = InActor->GetComponent<PhysicsComponent>();
        if (physicsComponent && physicsComponent->GetLayer() != PhysicsLayer::None)
        {
            PhysicsComponents[physicsComponent->GetLayer()].push_back(physicsComponent);
        }
    }
}

void GameManager::UnregisterActor(Actor* InActor)
{
    std::set<Actor*>& actorSet = Actors[InActor->GetRenderLayer()];

    if (actorSet.find(InActor) != actorSet.end())
    {
        PhysicsComponent* physicsComponent = InActor->GetComponent<PhysicsComponent>();
        if (physicsComponent)
        {
            // 물리 컴포넌트 제거
            auto& physicsObjects = PhysicsComponents[physicsComponent->GetLayer()];
            auto it = std::find(physicsObjects.begin(), physicsObjects.end(), physicsComponent);
            if (it != physicsObjects.end())
            {
                std::swap(*it, physicsObjects.back());	// 마지막 물리 컴포넌트와 스왑
                physicsObjects.pop_back();				// 마지막 물리 컴포넌트 제거
            }
        }
        actorSet.erase(InActor);
    }
}

void GameManager::ProcessCollisions()
{
    // 플레이어 본체
    PhysicsComponent* playerBody = nullptr;

    if (!PhysicsComponents[PhysicsLayer::Player].empty())
    {
        playerBody = *(PhysicsComponents[PhysicsLayer::Player].begin());
    }

    // 검 Player에서 직접 꺼내오기
    PhysicsComponent* swordComp = nullptr;

    if (MainPlayer && MainPlayer->GetSword())
    {
        swordComp = MainPlayer->GetSword()->GetComponent<PhysicsComponent>();
    }

    // 폭탄
    if (playerBody)
    {
        for (PhysicsComponent* bombComp : PhysicsComponents[PhysicsLayer::Bomb])
        {
            if (!bombComp)
            {
                continue;
            }
            if (!playerBody->IsCollision(bombComp))
            {
                continue;
            }

            Actor* playerActor = playerBody->GetOwner();
            Actor* bombActor = bombComp->GetOwner();

            if (!playerActor || !bombActor)
            {
                continue;
            }

            playerActor->OnOverlap(bombActor);
            bombActor->OnOverlap(playerActor);
        }
    }

    // --- 적: 플레이어 본체 ↔ GameOver, 검 ↔ 데미지 ---
    for (PhysicsComponent* enemyComp : PhysicsComponents[PhysicsLayer::Enemy])
    {
        if (!enemyComp)
        {
            continue;
        }

        Actor* enemyActor = enemyComp->GetOwner();

        if (!enemyActor)
        {
            continue;
        }

        // 본체가 닿으면 기존대로
        if (playerBody && playerBody->IsCollision(enemyComp))
        {
            Actor* playerActor = playerBody->GetOwner();

            if (playerActor)
            {
                playerActor->OnOverlap(enemyActor);
                enemyActor->OnOverlap(playerActor);
            }
        }

        // 검이 닿으면 데미지 적용 
        if (swordComp && swordComp->IsCollision(enemyComp))
        {
            Sword* sword = MainPlayer ? MainPlayer->GetSword() : nullptr;

            if (sword && sword->IsSwinging()) // 스윙 중일 때만
            {
                if (auto* enemy = dynamic_cast<Enemy*>(enemyActor))
                {
                    const int damage = MainPlayer ? MainPlayer->GetAttackPower() : 1;
                    enemy->TakeDamage(damage);
                }
            }
        }
    }
}

void GameManager::ProcessPendingDestroyActors()
{
    for (Actor* actor : PendingDestroyActors)
    {
        if (actor)
        {
            UnregisterActor(actor);
            actor->OnDestroy();
            delete actor;
        }
    }
    PendingDestroyActors.clear();
}

// 전체 파괴/스폰/리셋/상태 메시지
void GameManager::DestroyAllActors()
{
    PhysicsComponents.clear();

    for (auto& pair : Actors)
    {
        for (Actor* actor : pair.second)
        {
            if (actor)
            {
                actor->OnDestroy();
                delete actor;
            }
        }
        pair.second.clear();
    }
    Actors.clear();

    MainPlayer = nullptr;
    MainEnemy = nullptr;
    Spawner = nullptr;
    Timer = nullptr;
}

void GameManager::SpawnInitialActors()
{
    // 배경
    Factory::Get().SpawnActor<Background>(ResourceID::Background, RenderLayer::Background);

    // 플레이어
    MainPlayer = Factory::Get().SpawnActor<Player>(ResourceID::Player, RenderLayer::Player);

    // 적(pig)
    MainEnemy = Factory::Get().SpawnActor<Enemy>(ResourceID::Enemy, RenderLayer::Enemy);

    // 적 플레이어 기준 3시 방향 배치
    if (MainPlayer && MainEnemy)
    {
        const float PlayerX = MainPlayer->GetPosition().X;
        const float PlayerY = MainPlayer->GetPosition().Y;

        const float Offset = static_cast<float>(ActorDefaultSize * 3); // 오른쪽 3칸
        float EnemyX = PlayerX + Offset;
        float EnemyY = PlayerY;

        // 화면 경계 내로 클램프 
        const int EnemySize = MainEnemy->GetSize();
        const PointF ePivot = MainEnemy->GetPivot();
        const float Left = EnemySize * ePivot.X;
        const float Right = ScreenWidth - EnemySize * (1.0f - ePivot.X);
        const float Top = EnemySize * ePivot.Y;
        const float Bottom = ScreenHeight - EnemySize * (1.0f - ePivot.Y);

        if (EnemyX < Left)   
            EnemyX = Left;
        if (EnemyX > Right)  
            EnemyX = Right;
        if (EnemyY < Top)    
            EnemyY = Top;
        if (EnemyY > Bottom) 
            EnemyY = Bottom;

        MainEnemy->SetPosition(EnemyX, EnemyY);
    }

    // 스포너/타이머 (기존 구조 유지)
    Spawner = Factory::Get().SpawnActor<BombSpawner>(ResourceID::None, RenderLayer::Bomb);
    Timer = Factory::Get().SpawnActor<TimerUI>(ResourceID::None, RenderLayer::UI);

    // 적 위치에서 폭탄
    if (Spawner && MainEnemy)
    {
        Spawner->SetOwnerEnemy(static_cast<Enemy*>(MainEnemy));  // (주석) 적 위치에서 링샷
    }
}

void GameManager::ResetGame()
{
    DestroyAllActors();            // 씬 정리
    SpawnInitialActors();          // 초기 스폰
    State = GameState::Playing;    // 상태 복귀
}

void GameManager::RenderStateMessage()
{
    if (State == GameState::Playing) 
        return;

    const wchar_t* Text = nullptr;
    if (State == GameState::GameOver) 
        Text = L"GAME OVER — Press X to Restart";
    else if (State == GameState::Clear) 
        Text = L"CLEAR! — Press X to Restart";

    if (!Text || !BackBufferGraphics)
        return;

    // 중앙 텍스트 표시
    Gdiplus::FontFamily fontFamily(L"Segoe UI");
    Gdiplus::Font font(&fontFamily, 24, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush brush(Gdiplus::Color(220, 0, 0, 0));
    Gdiplus::StringFormat format;
    format.SetAlignment(Gdiplus::StringAlignmentCenter);
    format.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::RectF rect(0, 0, static_cast<Gdiplus::REAL>(ScreenWidth), static_cast<Gdiplus::REAL>(ScreenHeight));
    BackBufferGraphics->DrawString(Text, -1, &font, rect, &format, &brush);
}
