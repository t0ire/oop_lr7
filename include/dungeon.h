#pragma once

#include <vector>
#include <memory>
#include <atomic>

#include "npc.h"
#include "observer.h"
#include "os.h"

class Dungeon {
public:
    Dungeon(bool generateNPCs = true); 
    ~Dungeon();
    
    void addNPC(std::shared_ptr<NPC> npc);
    void printAll() const;
    void saveToFile(const std::string& filename) const;
    void loadFromFile(const std::string& filename);
    void battle(int range);
    
    void startSimulation(int durationSeconds = 30);
    void stopSimulation();
    void printMap() const;
    
    int getMoveDistance(const std::string& type) const;
    int getKillDistance(const std::string& type) const;
    
    void attachObserver(std::shared_ptr<Observer> observer);
    void notifyObservers(const std::string& message);
    
    size_t countAlive() const;
    size_t totalCount() const { return npcs.size(); }
    
private:
    std::vector<std::shared_ptr<NPC>> npcs;
    std::vector<std::shared_ptr<Observer>> observers;

    void* movementThread = nullptr;
    void* battleThread = nullptr;
    void* printingThread = nullptr;
    
    void* npcMutex = nullptr;
    void* consoleMutex = nullptr;
    void* battleQueueMutex = nullptr;
    
    std::atomic<bool> simulationRunning{false};
    std::atomic<bool> stopRequested{false};
    
    struct BattleTask {
        std::shared_ptr<NPC> attacker;
        std::shared_ptr<NPC> defender;
    };
    std::vector<BattleTask> battleQueue;
    
    long long simulationStartTime = 0;
    
    static void movementThreadFunc(void* arg);
    static void battleThreadFunc(void* arg);
    static void printingThreadFunc(void* arg);
    
    void movementLoop();
    void battleLoop();
    void printingLoop();
    
    void addBattleTask(const BattleTask& task);
    BattleTask getBattleTask();
    bool hasBattleTasks();
    
    static constexpr int MAP_WIDTH = 100;
    static constexpr int MAP_HEIGHT = 100;
    static constexpr int GAME_DURATION = 30; 
    static constexpr int MOVE_PROBABILITY = 70; 
};