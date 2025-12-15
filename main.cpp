#include <iostream>
#include <memory>
#include <thread>
#include <chrono>

#include "dungeon.h"
#include "observer.h"

int main() {
    Dungeon dungeon;
    
    auto fileObserver = std::make_shared<FileObserver>("dungeon_log.txt");
    auto consoleObserver = std::make_shared<ConsoleObserver>();
    
    dungeon.attachObserver(fileObserver);
    dungeon.attachObserver(consoleObserver);
    
    std::cout << "Начальное состояние (все NPC):\n";
    dungeon.printAll();
    
    std::cout << "\nНажмите Enter для запуска симуляции...";
    std::cin.ignore();
    
    dungeon.startSimulation(30);
    
    std::cout << "\nСимуляция запущена. Ожидание 35 секунд...\n";
    std::this_thread::sleep_for(std::chrono::seconds(35));
    
    dungeon.stopSimulation();
    
    std::cout << "Выжившие NPC:\n";
    dungeon.printAll();
    
    dungeon.saveToFile("dungeon_save.txt");
    
    std::cout << "\nЛог сохранен в 'dungeon_log.txt'\n";
    std::cout << "Сохранение игры в 'dungeon_save.txt'\n";
    std::cout << "\nПрограмма завершена.\n";
    
    return 0;
}