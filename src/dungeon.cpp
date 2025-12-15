#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <iomanip>
#include <random>
#include <chrono>

#include "dungeon.h"
#include "factory.h"
#include "visitor.h"
#include "os.h"

Dungeon::Dungeon(bool generateNPCs) {
    npcMutex = os::mutex_create();
    consoleMutex = os::mutex_create();
    battleQueueMutex = os::mutex_create();

    if (generateNPCs) {    
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> distX(0, MAP_WIDTH);
        std::uniform_int_distribution<> distY(0, MAP_HEIGHT);
        std::uniform_int_distribution<> distType(0, 2);
        
        for (int i = 0; i < 50; ++i) {
            Point pos(distX(gen), distY(gen));
            std::string name = "NPC_" + std::to_string(i+1);
            
            std::shared_ptr<NPC> npc;
            switch(distType(gen)) {
                case 0:
                    npc = std::make_shared<Orc>(name, pos);
                    break;
                case 1:
                    npc = std::make_shared<Knight>(name, pos);
                    break;
                case 2:
                    npc = std::make_shared<Bear>(name, pos);
                    break;
            }
            
            if (npc) {
                addNPC(npc);
            }
        }
    }
}

Dungeon::~Dungeon() {
    stopSimulation();
    
    if (npcMutex) os::mutex_destroy(npcMutex);
    if (consoleMutex) os::mutex_destroy(consoleMutex);
    if (battleQueueMutex) os::mutex_destroy(battleQueueMutex);
}

void Dungeon::addNPC(std::shared_ptr<NPC> npc) {
    os::mutex_lock(npcMutex);
    if (npc && npc->getPosition().isValid()) {
        npcs.push_back(npc);
    } else {
        os::mutex_lock(consoleMutex);
        std::cerr << "не удалось добавить NPC" << std::endl;
        os::mutex_unlock(consoleMutex);
    }
    os::mutex_unlock(npcMutex);
}

void Dungeon::printAll() const {
    os::mutex_lock(npcMutex);
    os::mutex_lock(consoleMutex);
    
    if (npcs.empty()) {
        std::cout << "подземелье пусто" << std::endl;
    } else {
        int index = 1;
        for (const auto& npc : npcs) {
            if (npc->isAlive()) {
                std::cout << std::setw(3) << index++ << ". ";
                npc->print();
            }
        }
        std::cout << std::endl;
    }
    
    os::mutex_unlock(consoleMutex);
    os::mutex_unlock(npcMutex);
}

void Dungeon::movementThreadFunc(void* arg) {
    Dungeon* dungeon = static_cast<Dungeon*>(arg);
    dungeon->movementLoop();
}

void Dungeon::battleThreadFunc(void* arg) {
    Dungeon* dungeon = static_cast<Dungeon*>(arg);
    dungeon->battleLoop();
}

void Dungeon::printingThreadFunc(void* arg) {
    Dungeon* dungeon = static_cast<Dungeon*>(arg);
    dungeon->printingLoop();
}

void Dungeon::movementLoop() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distDirection(0, 3); // 0: вверх, 1: вправо, 2: вниз, 3: влево
    std::uniform_int_distribution<> distMoveChance(0, 100); //вероятность движения
    
    while (!stopRequested) {
        os::thread_sleep(100); //задержка
        
        os::mutex_lock(npcMutex);
        
        for (auto& npc : npcs) {
            if (!npc->isAlive()) continue;
            
            if (distMoveChance(gen) <= MOVE_PROBABILITY) {
                int moveDist = getMoveDistance(npc->getType());
                
                if (moveDist > 0) {
                    Point currentPos = npc->getPosition();
                    Point newPos = currentPos;
                    
                    int direction = distDirection(gen);
                    switch (direction) {
                        case 0: 
                            newPos.y = std::max(0, currentPos.y - moveDist);
                            break;
                        case 1:
                            newPos.x = std::min(MAP_WIDTH, currentPos.x + moveDist);
                            break;
                        case 2: 
                            newPos.y = std::min(MAP_HEIGHT, currentPos.y + moveDist);
                            break;
                        case 3: 
                            newPos.x = std::max(0, currentPos.x - moveDist);
                            break;
                    }
                    
                    //новая позиция валидна
                    if (newPos.x >= 0 && newPos.x <= MAP_WIDTH && 
                        newPos.y >= 0 && newPos.y <= MAP_HEIGHT) {
                        npc->setPosition(newPos);
                    }
                }
            }
        }
        
        //проверка расстояний для битв
        for (size_t i = 0; i < npcs.size(); ++i) {
            if (!npcs[i]->isAlive()) continue;
            
            for (size_t j = i + 1; j < npcs.size(); ++j) {
                if (!npcs[j]->isAlive()) continue;
                
                double dist = npcs[i]->getPosition().distanceTo(npcs[j]->getPosition());
                int killDist = getKillDistance(npcs[i]->getType());
                
                if (dist <= killDist) {
                    //проверяем правила
                    if (npcs[i]->canAttack(npcs[j].get()) || npcs[j]->canAttack(npcs[i].get())) {
                        BattleTask task;
                        if (npcs[i]->canAttack(npcs[j].get())) {
                            task.attacker = npcs[i];
                            task.defender = npcs[j];
                        } else {
                            task.attacker = npcs[j];
                            task.defender = npcs[i];
                        }
                        addBattleTask(task);
                    }
                }
            }
        }
        
        os::mutex_unlock(npcMutex);
    }
}

void Dungeon::battleLoop() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distDice(1, 6);
    
    while (!stopRequested) {
        os::mutex_lock(battleQueueMutex);
        
        if (battleQueue.empty() && !stopRequested) {
            os::mutex_unlock(battleQueueMutex);
            os::thread_sleep(50);
            continue;
        }
        
        if (stopRequested) {
            os::mutex_unlock(battleQueueMutex);
            break;
        }
        
        BattleTask task = getBattleTask();
        os::mutex_unlock(battleQueueMutex);
        
        if (!task.attacker->isAlive() || !task.defender->isAlive()) {
            continue;
        }
        
        //бросок кубиков для атаки и защиты
        int attackPower = distDice(gen);
        int defensePower = distDice(gen);
        
        os::mutex_lock(consoleMutex);
        std::cout << "бой: " << task.attacker->getName() << " (" << task.attacker->getType() 
                  << ") vs " << task.defender->getName() << " (" << task.defender->getType() 
                  << ") | атака: " << attackPower << " vs защита: " << defensePower << std::endl;
        os::mutex_unlock(consoleMutex);
        
        if (task.attacker->canAttack(task.defender.get())) {
            if (attackPower > defensePower) {
                task.defender->die();
                
                os::mutex_lock(consoleMutex);
                std::cout << ">>> " << task.attacker->getName() << " убивает " 
                          << task.defender->getName() << " <<<" << std::endl;
                os::mutex_unlock(consoleMutex);
                
                notifyObservers(task.attacker->getName() + " убивает " + 
                               task.defender->getName());
            } else {
                os::mutex_lock(consoleMutex);
                std::cout << task.defender->getName() << " отбивается от атаки" << std::endl;
                os::mutex_unlock(consoleMutex);
            }
        }
        
        os::thread_sleep(50); 
    }
}

void Dungeon::printingLoop() {
    while (!stopRequested) {
        os::thread_sleep(1000); 
        
        if (stopRequested) break;
        
        printMap();
        
        long long currentTime = os::get_current_time_ms();
        long long elapsedSeconds = (currentTime - simulationStartTime) / 1000;
        
        if (elapsedSeconds >= GAME_DURATION) {
            stopRequested = true;
        }
    }
}

void Dungeon::printMap() const {
    os::mutex_lock(npcMutex);
    os::mutex_lock(consoleMutex);
    
    const int CELL_SIZE = 10;
    int rows = MAP_HEIGHT / CELL_SIZE + 1;
    int cols = MAP_WIDTH / CELL_SIZE + 1;
    
    std::vector<std::vector<char>> map(rows, std::vector<char>(cols, '.'));
    
    for (const auto& npc : npcs) {
        if (npc->isAlive()) {
            Point pos = npc->getPosition();
            int row = pos.y / CELL_SIZE;
            int col = pos.x / CELL_SIZE;
            
            if (row >= 0 && row < rows && col >= 0 && col < cols) {
                char symbol = '.';
                if (npc->getType() == "Orc") symbol = 'O';
                else if (npc->getType() == "Knight") symbol = 'K';
                else if (npc->getType() == "Bear") symbol = 'B';
                
                map[row][col] = symbol;
            }
        }
    }
    
    long long currentTime = os::get_current_time_ms();
    long long elapsedSeconds = (currentTime - simulationStartTime) / 1000;
    
    std::cout << "\nкарта подземелья" << std::endl;
    std::cout << "время: " << elapsedSeconds << "/" << GAME_DURATION << " сек" << std::endl;
    std::cout << "живых NPC: " << countAlive() << "/" << totalCount() << std::endl;
    std::cout << "легенда: O - орк, K - рыцарь, B - медведь, . - пусто\n" << std::endl;
    
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            std::cout << map[i][j] << ' ';
        }
        std::cout << std::endl;
    }
    std::cout << std::endl;
    
    os::mutex_unlock(consoleMutex);
    os::mutex_unlock(npcMutex);
}

void Dungeon::startSimulation(int durationSeconds) {
    if (simulationRunning) return;
    
    simulationRunning = true;
    stopRequested = false;
    simulationStartTime = os::get_current_time_ms();
    
    os::mutex_lock(consoleMutex);
    std::cout << "запуск симуляции на " << durationSeconds << " секунд" << std::endl;
    std::cout << "начало в " << simulationStartTime << " мс" << std::endl;
    os::mutex_unlock(consoleMutex);
    
    movementThread = os::thread_create(movementThreadFunc, this);
    battleThread = os::thread_create(battleThreadFunc, this);
    printingThread = os::thread_create(printingThreadFunc, this);
}

void Dungeon::stopSimulation() {
    if (!simulationRunning) return;
    
    stopRequested = true;
    simulationRunning = false;
    
    if (movementThread) os::thread_join(movementThread);
    if (battleThread) os::thread_join(battleThread);
    if (printingThread) os::thread_join(printingThread);
    
    movementThread = nullptr;
    battleThread = nullptr;
    printingThread = nullptr;
    
    os::mutex_lock(consoleMutex);
    std::cout << "\nсимуляция завершена" << std::endl;
    std::cout << "время окончания: " << os::get_current_time_ms() << " мс" << std::endl;
    std::cout << "выжившие NPC (" << countAlive() << "):" << std::endl;
    os::mutex_unlock(consoleMutex);
    
    printAll();
}

int Dungeon::getMoveDistance(const std::string& type) const {
    if (type == "Orc") return 20;
    if (type == "Knight") return 30;
    if (type == "Bear") return 5;
    return 0;
}

int Dungeon::getKillDistance(const std::string& type) const {
    //все убивают на расстоянии 10
    return 10;
}

void Dungeon::addBattleTask(const BattleTask& task) {
    os::mutex_lock(battleQueueMutex);
    battleQueue.push_back(task);
    os::mutex_unlock(battleQueueMutex);
}

Dungeon::BattleTask Dungeon::getBattleTask() {
    BattleTask task;
    if (!battleQueue.empty()) {
        task = battleQueue.back();
        battleQueue.pop_back();
    }
    return task;
}

bool Dungeon::hasBattleTasks() {
    return !battleQueue.empty();
}

void Dungeon::saveToFile(const std::string& filename) const {
    os::mutex_lock(npcMutex);
    std::ofstream file(filename);
    if (!file.is_open()) {
        os::mutex_lock(consoleMutex);
        std::cerr << "ошибка открытия файла" << filename << std::endl;
        os::mutex_unlock(consoleMutex);
        os::mutex_unlock(npcMutex);
        return;
    }
    
    file << "# Файл сохранения подземелья" << std::endl;
    file << "# Формат: Тип Имя X Y" << std::endl;
    file << "# Типы: Orc, Knight, Bear" << std::endl;
    file << "# Координаты: 0-500" << std::endl;
    file << std::endl;
    
    int saved = 0;
    for (const auto& npc : npcs) {
        if (npc->isAlive()) {
            file << npc->getType() << " " 
                 << npc->getName() << " "
                 << npc->getPosition().x << " " 
                 << npc->getPosition().y << std::endl;
            saved++;
        }
    }
    
    file.close();
    
    os::mutex_lock(consoleMutex);
    std::cout << "сохранено " << saved << " персонажей в файл '" << filename << "'" << std::endl;
    os::mutex_unlock(consoleMutex);
    os::mutex_unlock(npcMutex);
}

void Dungeon::loadFromFile(const std::string& filename) {
    os::mutex_lock(npcMutex);
    std::ifstream file(filename);
    if (!file.is_open()) {
        os::mutex_lock(consoleMutex);
        std::cerr << "ошибка открытия файла" << filename << std::endl;
        os::mutex_unlock(consoleMutex);
        os::mutex_unlock(npcMutex);
        return;
    }
    
    std::string line;
    int loaded = 0;
    int lineNum = 0;
    
    while (std::getline(file, line)) {
        lineNum++;
        if (line.empty() || line[0] == '#') continue;
        
        auto npc = NPCFactory::createNPCFromString(line);
        if (npc) {
            npcs.push_back(npc);
            loaded++;
        } else {
            os::mutex_lock(consoleMutex);
            std::cerr << "ошибка в строке " << lineNum << ": " << line << std::endl;
            os::mutex_unlock(consoleMutex);
        }
    }
    
    file.close();
    
    os::mutex_lock(consoleMutex);
    std::cout << "загружено " << loaded << " персонажей из файла '" << filename << "'" << std::endl;
    os::mutex_unlock(consoleMutex);
    os::mutex_unlock(npcMutex);
}

void Dungeon::battle(int range) {
    // Сначала делаем копию NPC под блокировкой
    std::vector<std::shared_ptr<NPC>> npcsCopy;
    
    {
        os::mutex_lock(npcMutex);
        if (npcs.empty()) {
            os::mutex_lock(consoleMutex);
            std::cout << "нет персонажей" << std::endl;
            os::mutex_unlock(consoleMutex);
            return;
        }
        
        npcsCopy = npcs;  // Копируем
    }  // Разблокируем мьютекс здесь!
    
    notifyObservers("начало битвы, удар: " + std::to_string(range) + "м");
    
    bool battleOccurred = false;
    
    for (size_t i = 0; i < npcsCopy.size(); ++i) {
        if (!npcsCopy[i]->isAlive()) continue;
        
        for (size_t j = 0; j < npcsCopy.size(); ++j) {
            if (i == j) continue;
            if (!npcsCopy[j]->isAlive()) continue;
            
            double dist = npcsCopy[i]->getPosition().distanceTo(npcsCopy[j]->getPosition());
            if (dist <= range) {
                battleOccurred = true;
                BattleVisitor visitor(npcsCopy[i], this);
                npcsCopy[j]->accept(visitor);
            }
        }
    }
    
    if (!battleOccurred) {
        os::mutex_lock(consoleMutex);
        std::cout << "никто не находится в радиусе боя" << std::endl;
        os::mutex_unlock(consoleMutex);
        notifyObservers("персонажи слишком далеко");
    }
    
    // Удаление мёртвых - снова блокировка
    {
        os::mutex_lock(npcMutex);
        size_t before = npcs.size();
        npcs.erase(
            std::remove_if(npcs.begin(), npcs.end(),
                [](const std::shared_ptr<NPC>& npc) { return !npc->isAlive(); }),
            npcs.end()
        );
        size_t killed = before - npcs.size();
        os::mutex_unlock(npcMutex);
        
        notifyObservers("конец битвы. убито: " + std::to_string(killed) + 
                       ", осталось: " + std::to_string(countAlive()));
    }
}

void Dungeon::attachObserver(std::shared_ptr<Observer> observer) {
    observers.push_back(observer);
}

void Dungeon::notifyObservers(const std::string& message) {
    for (const auto& observer : observers) {
        observer->update(message);
    }
}

size_t Dungeon::countAlive() const {
    os::mutex_lock(npcMutex);
    size_t count = std::count_if(npcs.begin(), npcs.end(),
        [](const std::shared_ptr<NPC>& npc) { return npc->isAlive(); });
    os::mutex_unlock(npcMutex);
    return count;
}