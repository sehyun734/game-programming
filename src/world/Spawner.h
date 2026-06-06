#pragma once
#include <SDL.h>
#include <cstdlib>
#include <vector>
#include <memory>
#include "world/World.h"
#include "entities/Enemy.h"
#include "entities/enemies/Slayer.h"
#include "entities/enemies/Warden.h"
#include "entities/enemies/Shooter.h"
#include "entities/enemies/Shaman.h"
#include "entities/enemies/Laserer.h"
#include "entities/Item.h"
#include "entities/items/Heal.h"
#include "core/Camera2D.h"
#include "math/Vec2.h"

class Spawner {
public:
    void SetTexture(SDL_Texture* t) { _tex = t; }

    void Update(float dt, const World& world, const Camera2D& cam, std::vector<std::unique_ptr<Enemy>>& enemies, std::vector<std::unique_ptr<Item>>& items) {
        UpdateEnemySpawn(world, cam, enemies);
        UpdateItemSpawn(world, items);

        if (_enemyTimer      > 0.0f) _enemyTimer      -= dt;
        if (_enemyScaleTimer > 0.0f) _enemyScaleTimer -= dt;
        if (_itemTimer       > 0.0f) _itemTimer       -= dt;
    }

private:
    SDL_Texture* _tex = nullptr;

    float _initEnemyInterval = 3.0f;   // 초기 적 소환 간격 (s)
    float _minEnemyInterval  = 1.5f;   // 최소 적 소환 간격 (s)
    float _enemyIntervalStep = 0.2f;   // 간격 감소량 (s)
    float _enemyScalePeriod  = 15.0f;  // 간격 감소 주기 (s)
    float _spawnMargin       = 60.0f;  // 카메라 영역 밖 소환 여유 (px)

    float _itemSpawnInterval = 10.0f;  // 아이템 소환 간격 (s)
    int   _maxItems          = 5;      // 동시 최대 아이템 수

    float _enemyInterval   = _initEnemyInterval;
    float _enemyTimer      = _initEnemyInterval;
    float _enemyScaleTimer = _enemyScalePeriod;
    float _itemTimer       = _itemSpawnInterval;

    // 일정 주기마다 적 소환 간격을 최솟값까지 단계적으로 감소
    void UpdateEnemySpawn(const World& world, const Camera2D& cam, std::vector<std::unique_ptr<Enemy>>& enemies) {
        if (_enemyScaleTimer <= 0.0f) {
            _enemyInterval   = std::max(_minEnemyInterval, _enemyInterval - _enemyIntervalStep);
            _enemyScaleTimer = _enemyScalePeriod;
        }
        if (_enemyTimer <= 0.0f) {
            SpawnEnemy(world, cam, enemies);
            _enemyTimer = _enemyInterval;
        }
    }

    // 최대 아이템 수 미만일 때만 아이템을 소환
    void UpdateItemSpawn(const World& world, std::vector<std::unique_ptr<Item>>& items) {
        if (_itemTimer > 0.0f) return;
        _itemTimer = _itemSpawnInterval;
        int active = 0;
        for (const auto& item : items) if (item->IsActive()) active++;
        if (active < _maxItems) SpawnItem(world, items);
    }

    // 카메라 경계 바깥 4면 중 하나에서 랜덤 위치를 반환
    Vec2 PickEnemySpawnPos(const World& world, const Camera2D& cam) const {
        float wl = world.GetWall();
        float wr = world.GetWidth()  - wl;
        float wt = world.GetWall();
        float wb = world.GetHeight() - wt;

        float cl = std::max(wl, cam.GetX() - _spawnMargin);
        float cr = std::min(wr, cam.GetX() + cam.GetScreenW() + _spawnMargin);
        float ct = std::max(wt, cam.GetY() - _spawnMargin);
        float cb = std::min(wb, cam.GetY() + cam.GetScreenH() + _spawnMargin);

        auto rnd = [](float lo, float hi) { return lo + (float)rand() / (float)RAND_MAX * (hi - lo); };

        switch (rand() % 4) {
            case 0: return { rnd(wl, wr), ct };           // 상단
            case 1: return { rnd(wl, wr), cb };           // 하단
            case 2: return { cl,          rnd(wt, wb) };  // 좌측
            default:return { cr,          rnd(wt, wb) };  // 우측
        }
    }

    void SpawnEnemy(const World& world, const Camera2D& cam, std::vector<std::unique_ptr<Enemy>>& enemies) {
        Vec2 pos = PickEnemySpawnPos(world, cam);
        switch (rand() % 5) {
            case 0: enemies.push_back(std::make_unique<Slayer> (pos.x, pos.y)); break;
            case 1: enemies.push_back(std::make_unique<Warden> (pos.x, pos.y)); break;
            case 2: enemies.push_back(std::make_unique<Shooter>(pos.x, pos.y)); break;
            case 3: enemies.push_back(std::make_unique<Shaman> (pos.x, pos.y)); break;
            case 4: enemies.push_back(std::make_unique<Laserer>(pos.x, pos.y)); break;
        }
        enemies.back()->SetTexture(_tex);
    }

    void SpawnItem(const World& world, std::vector<std::unique_ptr<Item>>& items) {
        float margin = world.GetWall() + 30.0f;
        float x = margin + (float)rand() / (float)RAND_MAX * (world.GetWidth()  - 2.0f * margin);
        float y = margin + (float)rand() / (float)RAND_MAX * (world.GetHeight() - 2.0f * margin);
        items.push_back(std::make_unique<Heal>(x, y));
    }
};
