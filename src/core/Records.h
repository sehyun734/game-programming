#pragma once
#include <vector>
#include <string>
#include <fstream>
#include <algorithm>
#include <ctime>
#include "nlohmann/json.hpp"

using json = nlohmann::json;

struct RecordEntry {
    float       survivalTime = 0.0f;  // 생존 시간 (s)
    std::time_t playedAt     = 0;     // 플레이 종료 유닉스 타임스탬프
    int         warden  = 0;
    int         shooter = 0;
    int         slayer  = 0;
    int         laserer = 0;
    int         shaman  = 0;
    int Total() const { return warden + shooter + slayer + laserer + shaman; }
};

class Records {
public:
    void Load(const std::string& path) {
        _path = path;
        std::ifstream f(path);
        if (!f.is_open()) return;
        json j = json::parse(f, nullptr, false);
        if (j.is_discarded() || !j.is_array()) return;
        for (auto& r : j) {
            RecordEntry e;
            e.survivalTime = r.value("time",      0.0f);
            e.warden       = r.value("warden",    0);
            e.shooter      = r.value("shooter",   0);
            e.slayer       = r.value("slayer",    0);
            e.laserer      = r.value("laserer",   0);
            e.shaman       = r.value("shaman",    0);
            e.playedAt     = (std::time_t)r.value("played_at", 0LL);
            _records.push_back(e);
        }
        Sort();
    }

    void Add(RecordEntry e) {
        e.playedAt = std::time(nullptr);
        _records.push_back(e);
        Sort();
        Save();
    }

    const std::vector<RecordEntry>& GetAll() const { return _records; }

private:
    std::vector<RecordEntry> _records;
    std::string _path;

    // Total() 기준 내림차순 정렬
    void Sort() {
        std::sort(_records.begin(), _records.end(),
            [](const RecordEntry& a, const RecordEntry& b) { return a.Total() > b.Total(); });
    }

    void Save() const {
        if (_path.empty()) return;
        json j = json::array();
        for (auto& e : _records) {
            j.push_back({
                {"time",      e.survivalTime},
                {"warden",    e.warden},
                {"shooter",   e.shooter},
                {"slayer",    e.slayer},
                {"laserer",   e.laserer},
                {"shaman",    e.shaman},
                {"played_at", (long long)e.playedAt}
            });
        }
        std::ofstream f(_path);
        f << j.dump(2);
    }
};
