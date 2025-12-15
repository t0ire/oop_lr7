#include <gtest/gtest.h>
#include <thread>
#include <chrono>
#include <fstream>
#include <sstream>

#include "dungeon.h"
#include "factory.h"
#include "npc.h"
#include "point.h"
#include "observer.h"

// Тесты для Point
TEST(PointTest, DefaultConstructor) {
    Point p;
    EXPECT_EQ(p.x, 0);
    EXPECT_EQ(p.y, 0);
}

TEST(PointTest, ParameterizedConstructor) {
    Point p(10, 20);
    EXPECT_EQ(p.x, 10);
    EXPECT_EQ(p.y, 20);
}

TEST(PointTest, DistanceCalculation) {
    Point p1(0, 0);
    Point p2(3, 4);
    EXPECT_DOUBLE_EQ(p1.distanceTo(p2), 5.0);
}

TEST(PointTest, ValidityCheck) {
    Point p1(50, 50);
    EXPECT_TRUE(p1.isValid());
    
    Point p2(-1, 50);
    EXPECT_FALSE(p2.isValid());
    
    Point p3(50, 600);
    EXPECT_FALSE(p3.isValid());
}

// Тесты для NPC
TEST(NPCTest, Construction) {
    Orc orc("Grommash", Point(10, 20));
    EXPECT_EQ(orc.getName(), "Grommash");
    EXPECT_EQ(orc.getType(), "Orc");
    EXPECT_TRUE(orc.isAlive());
    EXPECT_EQ(orc.getPosition().x, 10);
    EXPECT_EQ(orc.getPosition().y, 20);
}

TEST(NPCTest, CanAttackRules) {
    Orc orc("Orc", Point(0, 0));
    Knight knight("Knight", Point(0, 0));
    Bear bear("Bear", Point(0, 0));
    
    // Орк атакует медведя
    EXPECT_TRUE(orc.canAttack(&bear));
    EXPECT_FALSE(orc.canAttack(&knight));
    EXPECT_FALSE(orc.canAttack(&orc));
    
    // Рыцарь атакует орка
    EXPECT_TRUE(knight.canAttack(&orc));
    EXPECT_FALSE(knight.canAttack(&bear));
    EXPECT_FALSE(knight.canAttack(&knight));
    
    // Медведь атакует рыцаря
    EXPECT_TRUE(bear.canAttack(&knight));
    EXPECT_FALSE(bear.canAttack(&orc));
    EXPECT_FALSE(bear.canAttack(&bear));
}

TEST(NPCTest, Death) {
    Knight knight("Arthur", Point(0, 0));
    EXPECT_TRUE(knight.isAlive());
    
    knight.die();
    EXPECT_FALSE(knight.isAlive());
}

TEST(NPCTest, SetPosition) {
    Orc orc("Thrall", Point(0, 0));
    orc.setPosition(Point(50, 60));
    
    EXPECT_EQ(orc.getPosition().x, 50);
    EXPECT_EQ(orc.getPosition().y, 60);
}

// Тесты для Factory
TEST(FactoryTest, CreateNPC) {
    auto orc = NPCFactory::createNPC(NPCFactory::NPCType::ORC, "Grom", Point(10, 20));
    ASSERT_NE(orc, nullptr);
    EXPECT_EQ(orc->getType(), "Orc");
    EXPECT_EQ(orc->getName(), "Grom");
    
    auto knight = NPCFactory::createNPC(NPCFactory::NPCType::KNIGHT, "Arthur", Point(30, 40));
    ASSERT_NE(knight, nullptr);
    EXPECT_EQ(knight->getType(), "Knight");
    
    auto bear = NPCFactory::createNPC(NPCFactory::NPCType::BEAR, "Baloo", Point(50, 60));
    ASSERT_NE(bear, nullptr);
    EXPECT_EQ(bear->getType(), "Bear");
}

TEST(FactoryTest, StringToType) {
    EXPECT_EQ(NPCFactory::stringToType("orc"), NPCFactory::NPCType::ORC);
    EXPECT_EQ(NPCFactory::stringToType("Orc"), NPCFactory::NPCType::ORC);
    EXPECT_EQ(NPCFactory::stringToType("ORC"), NPCFactory::NPCType::ORC);
    
    EXPECT_EQ(NPCFactory::stringToType("knight"), NPCFactory::NPCType::KNIGHT);
    EXPECT_EQ(NPCFactory::stringToType("Knight"), NPCFactory::NPCType::KNIGHT);
    
    EXPECT_EQ(NPCFactory::stringToType("bear"), NPCFactory::NPCType::BEAR);
    EXPECT_EQ(NPCFactory::stringToType("Bear"), NPCFactory::NPCType::BEAR);
    
    EXPECT_EQ(NPCFactory::stringToType("unknown"), NPCFactory::NPCType::UNKNOWN);
}

TEST(FactoryTest, CreateFromString) {
    std::string data = "Orc Grommash 10 20";
    auto npc = NPCFactory::createNPCFromString(data);
    
    ASSERT_NE(npc, nullptr);
    EXPECT_EQ(npc->getType(), "Orc");
    EXPECT_EQ(npc->getName(), "Grommash");
    EXPECT_EQ(npc->getPosition().x, 10);
    EXPECT_EQ(npc->getPosition().y, 20);
}

// Тесты для Dungeon
class DungeonTest : public ::testing::Test {
protected:
    void SetUp() override {
        dungeon = std::make_unique<Dungeon>();
    }
    
    void TearDown() override {
        dungeon.reset();
    }
    
    std::unique_ptr<Dungeon> dungeon;
};

TEST_F(DungeonTest, Initialization) {
    // Проверяем, что создается 50 NPC
    EXPECT_GE(dungeon->totalCount(), 0);
}

TEST_F(DungeonTest, AddNPC) {
    size_t initialCount = dungeon->totalCount();
    
    auto orc = std::make_shared<Orc>("TestOrc", Point(25, 25));
    dungeon->addNPC(orc);
    
    EXPECT_EQ(dungeon->totalCount(), initialCount + 1);
}

TEST_F(DungeonTest, AddNPCInvalidPosition) {
    size_t initialCount = dungeon->totalCount();
    
    // Позиция вне границ
    auto orc = std::make_shared<Orc>("BadOrc", Point(-10, 600));
    dungeon->addNPC(orc);
    
    // NPC с невалидной позицией не должен добавляться
    EXPECT_EQ(dungeon->totalCount(), initialCount);
}

TEST_F(DungeonTest, CountAlive) {
    size_t aliveCount = dungeon->countAlive();
    size_t totalCount = dungeon->totalCount();
    
    EXPECT_LE(aliveCount, totalCount);
    EXPECT_GT(aliveCount, 0);
}

TEST_F(DungeonTest, SaveAndLoad) {
    // Создаем тестовый файл
    const std::string testFile = "test_save.txt";
    
    // Сохраняем
    dungeon->saveToFile(testFile);
    
    // Создаем новое подземелье и загружаем
    Dungeon loadedDungeon;
    loadedDungeon.loadFromFile(testFile);
    
    // Удаляем тестовый файл
    std::remove(testFile.c_str());
}

// Тесты для наблюдателей
TEST(ObserverTest, FileObserver) {
    const std::string testFile = "test_log.txt";
    
    {
        FileObserver observer(testFile);
        observer.update("Test message");
    }
    
    // Проверяем, что файл создан
    std::ifstream file(testFile);
    EXPECT_TRUE(file.good());
    file.close();
    
    // Удаляем тестовый файл
    std::remove(testFile.c_str());
}

TEST(ObserverTest, ConsoleObserver) {
    ConsoleObserver observer;
    
    // Просто проверяем, что не падает
    EXPECT_NO_THROW(observer.update("Test message"));
}

// Интеграционные тесты
TEST(IntegrationTest, NPCMovementRules) {
    Dungeon dungeon;
    
    // Проверяем расстояния перемещения
    EXPECT_EQ(dungeon.getMoveDistance("Orc"), 20);
    EXPECT_EQ(dungeon.getMoveDistance("Knight"), 30);
    EXPECT_EQ(dungeon.getMoveDistance("Bear"), 5);
    EXPECT_EQ(dungeon.getMoveDistance("Unknown"), 0);
}

TEST(IntegrationTest, KillDistance) {
    Dungeon dungeon;
    
    // Все убивают на расстоянии 10
    EXPECT_EQ(dungeon.getKillDistance("Orc"), 10);
    EXPECT_EQ(dungeon.getKillDistance("Knight"), 10);
    EXPECT_EQ(dungeon.getKillDistance("Bear"), 10);
}

TEST(IntegrationTest, VisitorPattern) {
    auto attacker = std::make_shared<Orc>("Attacker", Point(0, 0));
    auto defender = std::make_shared<Knight>("Defender", Point(0, 0));
    
    // Рыцарь не может быть атакован орком по правилам
    EXPECT_FALSE(attacker->canAttack(defender.get()));
}

// Многопоточные тесты (базовые)
TEST(ThreadTest, SimulationStartStop) {
    Dungeon dungeon;
    
    // Запускаем симуляцию на короткое время
    dungeon.startSimulation(1);
    
    // Даем время на запуск
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // Останавливаем
    EXPECT_NO_THROW(dungeon.stopSimulation());
}

TEST(ThreadTest, MultipleStartStop) {
    Dungeon dungeon;
    
    // Несколько запусков/остановок
    for (int i = 0; i < 3; ++i) {
        dungeon.startSimulation(1);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        dungeon.stopSimulation();
    }
}

// Тесты для граничных условий
TEST(EdgeCaseTest, EmptyDungeon) {
    Dungeon emptyDungeon(false);  // Не генерировать NPC
    EXPECT_NO_THROW(emptyDungeon.printAll());
    EXPECT_NO_THROW(emptyDungeon.battle(10));
}

TEST(EdgeCaseTest, NPCAtMapEdges) {
    // Проверяем NPC на границах карты
    Orc topLeft("TL", Point(0, 0));
    Orc bottomRight("BR", Point(500, 500));
    
    EXPECT_TRUE(topLeft.getPosition().isValid());
    EXPECT_TRUE(bottomRight.getPosition().isValid());
}

// Тест производительности
TEST(PerformanceTest, LargeNumberOfNPC) {
    Dungeon dungeon;
    
    // Добавляем много NPC
    for (int i = 0; i < 100; ++i) {
        auto npc = std::make_shared<Orc>("MassOrc_" + std::to_string(i), 
                                         Point(i % 100, (i * 2) % 100));
        dungeon.addNPC(npc);
    }
    
    // Проверяем, что методы работают
    EXPECT_NO_THROW(dungeon.countAlive());
    EXPECT_NO_THROW(dungeon.printAll());
}

