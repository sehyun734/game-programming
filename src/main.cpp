#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <algorithm>
#include <vector>
#include <memory>

#include "core/Timer.h"
#include "core/Input.h"
#include "core/Records.h"
#include "helper/FontHelper.h"
#include "core/Camera2D.h"
#include "entities/player/Player.h"
#include "entities/Item.h"
#include "entities/items/Heal.h"
#include "entities/Attack.h"
#include "helper/Collision.h"
#include "world/World.h"
#include "world/Spawner.h"
#include "ui/StartScreen.h"
#include "ui/PlayingHUD.h"
#include "ui/GameOverScreen.h"
#include "ui/RecordsScreen.h"
#include "ui/PauseScreen.h"

enum class GameState { Start, Playing, Paused, GameOver, Records };

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    IMG_Init(IMG_INIT_PNG);
    TTF_Init();

    const int screenW = 800, screenH = 600;

    SDL_Window*   win = SDL_CreateWindow("Game", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, screenW, screenH, SDL_WINDOW_SHOWN);
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    SDL_Texture* actorTex = IMG_LoadTexture(ren, "assets/sprites/actors.png");

    {  // FontHelper 소멸자가 TTF_Quit 전에 실행되도록 스코프 한정
        FontHelper fontSm, fontMd, fontLg;
        fontSm.Init(ren, "assets/fonts/neodgm.ttf", 16);
        fontMd.Init(ren, "assets/fonts/neodgm.ttf", 22);
        fontLg.Init(ren, "assets/fonts/neodgm.ttf", 34);

        Timer    timer;
        Input    input{};
        Camera2D cam(screenW, screenH);

        World world;
        Vec2  center = world.GetCenter();

        Player  player(center.x, center.y); player.SetTexture(actorTex);
        Spawner spawner; spawner.SetTexture(actorTex);

        std::vector<std::unique_ptr<Enemy>>  enemies;
        std::vector<std::unique_ptr<Attack>> attacks;
        std::vector<std::unique_ptr<Item>>   items;

        cam.FollowImmediate(center.x, center.y);

        Records     records;
        records.Load("records.json");
        RecordEntry currRecord;

        GameState state = GameState::Start;

        auto ResetGame = [&]() {
            Vec2 c  = world.GetCenter();
            player  = Player(c.x, c.y);  player.SetTexture(actorTex);
            spawner = Spawner();         spawner.SetTexture(actorTex);
            enemies.clear();
            attacks.clear();
            items.clear();
            cam.FollowImmediate(c.x, c.y);
            currRecord = RecordEntry{};
        };

        StartScreen    startScreen(screenW, screenH);
        PlayingHUD     playingHUD(screenW, screenH);
        GameOverScreen gameOverScreen(screenW, screenH);
        RecordsScreen  recordsScreen(screenW, screenH);
        PauseScreen    pauseScreen(screenW, screenH);

        bool isRunning = true;

        while (isRunning) {
            // dt를 0.05s로 상한을 두어 일시정지 후 큰 시간 진행 방지
            float dt = std::min(timer.Reset(), 0.05f);

            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_QUIT) isRunning = false;
                if (e.type == SDL_KEYDOWN && e.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
                    if      (state == GameState::Playing) state = GameState::Paused;
                    else if (state == GameState::Paused)  state = GameState::Playing;
                    else if (state == GameState::Records) state = GameState::Start;
                }
            }
            input.Update();

            Vec2 mouse   = input.GetMouseScreen();
            int  mx      = (int)mouse.x, my = (int)mouse.y;
            bool clicked = input.IsMousePressed(0);

            // 화면 상태 전환 처리
            if (state == GameState::Start) {
                Transition t = startScreen.HandleInput(mx, my, clicked);
                if (t == Transition::StartGame) { 
                    ResetGame(); 
                    state = GameState::Playing; 
                }
                if (t == Transition::ToRecords) state = GameState::Records;
                if (t == Transition::Quit)      isRunning = false;
            } else if (state == GameState::Records) {
                if (recordsScreen.HandleInput(mx, my, clicked) == Transition::CloseRecords) state = GameState::Start;
            } else if (state == GameState::Paused) {
                Transition t = pauseScreen.HandleInput(mx, my, clicked);
                if (t == Transition::ResumePause) state = GameState::Playing;
                if (t == Transition::ToStart)     state = GameState::Start;
            } else if (state == GameState::GameOver) {
                Transition t = gameOverScreen.HandleInput(mx, my, clicked);
                if (t == Transition::Restart) {
                    ResetGame();
                    state = GameState::Playing;
                }
                if (t == Transition::ToStart) state = GameState::Start;
            }

            // 게임 플레이 업데이트
            else if (state == GameState::Playing) {
                currRecord.survivalTime += dt;

                Vec2 playerCenter = player.GetCenter();
                spawner.Update(dt, world, cam, enemies, items);
                player.Update(input, cam, dt, attacks);
                world.Clamp(player);
                for (auto& en : enemies) { en->Update(dt, playerCenter, attacks, world); world.Clamp(*en); }
                enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const auto& en) { return !en->IsActive(); }), enemies.end());
                cam.FollowSmooth(player.GetPos().x, player.GetPos().y, 8.0f, dt);
                cam.ClampToBounds(world.GetWidth(), world.GetHeight());

                for (auto& item : items) item->Update(dt);
                for (auto& a : attacks) {
                    a->Update(dt);
                    // 이동 중인 공격이 월드 밖으로 나가면 비활성화
                    if (a->IsMoving() && !world.IsInBounds(a->GetPos())) a->Deactivate();
                }

                // 플레이어 공격과 적 충돌 처리
                for (auto& a : attacks) {
                    if (!a->IsActive() || !a->IsPlayerTeam()) continue;
                    bool hitAny = false;
                    for (auto& en : enemies) {
                        if (en->IsDead() || !CheckOBB(*a, *en)) continue;
                        en->TakeHit((en->GetPos() - a->GetSourcePos()).Normalized(), a->GetDamage());
                        // 처치 시 탄약 수급 및 킬 기록 갱신
                        if (en->IsDead()) {
                            player.AddAmmo();
                            switch (en->GetType()) {
                                case EnemyType::Warden:  currRecord.warden++;  break;
                                case EnemyType::Shooter: currRecord.shooter++; break;
                                case EnemyType::Slayer:  currRecord.slayer++;  break;
                                case EnemyType::Laserer: currRecord.laserer++; break;
                                case EnemyType::Shaman:  currRecord.shaman++;  break;
                            }
                        }
                        hitAny = true;
                        if (a->IsMoving()) break;  // 투사체는 첫 충돌에서 탈출
                    }
                    if (hitAny) a->Deactivate();
                    // 반사 가능한 플레이어 공격이 편향 가능한 적 공격과 겹치면 반사
                    if (a->IsActive() && a->CanDeflect())
                        for (auto& ea : attacks)
                            if (ea->IsActive() && ea->IsEnemyTeam() && ea->IsDeflectable() && CheckOBB(*a, *ea))
                                player.DeflectAttack(*ea, input, cam);
                }

                // 적 공격과 플레이어 충돌 처리
                for (auto& a : attacks) {
                    if (!a->IsActive() || !a->IsEnemyTeam()) continue;
                    if (!player.IsDead() && !player.IsPhasing() && CheckOBB(*a, player)) {
                        player.TakeHit((player.GetPos() - a->GetSourcePos()).Normalized(), a->GetDamage());
                        a->Deactivate();
                    }
                }

                if (!player.IsDead()) {
                    // 몸통 접촉 피해
                    if (!player.IsPhasing())
                        for (auto& en : enemies)
                            if (!en->IsDead() && en->IsContactDamage() && CheckAABB(*en, player))
                                player.TakeHit((player.GetPos() - en->GetPos()).Normalized(), 1);
                    // 아이템 픽업
                    for (auto& item : items)
                        if (item->IsActive() && CheckAABB(player, *item)) {
                            item->OnPickup(player);
                            item->Deactivate();
                        }
                }

                if (player.IsDead()) {
                    records.Add(currRecord);
                    state = GameState::GameOver;
                }
            }

            // 렌더링
            SDL_SetRenderDrawColor(ren, 20, 20, 28, 255);
            SDL_RenderClear(ren);

            if (state == GameState::Start || state == GameState::Records) {
                startScreen.Render(ren, fontLg, fontMd, mx, my);
                if (state == GameState::Records)
                    recordsScreen.Render(ren, fontLg, fontMd, fontSm, mx, my, records);
            } else {
                world.Render(ren, cam);
                for (auto& item : items) item->Render(ren, cam);
                for (auto& a : attacks)  a->Render(ren, cam);
                for (auto& en : enemies) en->Render(ren, cam);
                player.Render(ren, cam);
                playingHUD.Render(ren, fontSm, currRecord);

                if (state == GameState::Paused)
                    pauseScreen.Render(ren, fontLg, fontMd, mx, my, currRecord);
                if (state == GameState::GameOver)
                    gameOverScreen.Render(ren, fontLg, fontMd, fontSm, mx, my, currRecord);
            }

            // 비활성 공격의 OnDeactivate 처리 후 제거
            // 렌더링 후 실행해야 충돌 프레임에도 히트박스가 화면에 표시됨
            for (size_t i = 0, n = attacks.size(); i < n; i++)
                if (!attacks[i]->IsActive()) attacks[i]->OnDeactivate(attacks);
            attacks.erase(std::remove_if(attacks.begin(), attacks.end(),
                [](const auto& a) { return !a->IsActive(); }), attacks.end());
            items.erase(std::remove_if(items.begin(), items.end(),
                [](const auto& i) { return !i->IsActive(); }), items.end());

            SDL_RenderPresent(ren);
        }
    } 

    if (actorTex) SDL_DestroyTexture(actorTex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
    return 0;
}
