#include <iostream>

#include "visitor.h"
#include "npc.h"
#include "dungeon.h"

BattleVisitor::BattleVisitor(std::shared_ptr<NPC> attacker, Dungeon* dungeon)
    : attacker(attacker), dungeon(dungeon) {}

void BattleVisitor::processBattle(NPC* defender) {
    if (!attacker->isAlive() || !defender->isAlive()) {
        return;
    }
    
    if (attacker->canAttack(defender)) {
        defender->die();
        dungeon->notifyObservers(attacker->getName() + " убивает " + defender->getName());
    }
}

void BattleVisitor::visit(Orc* orc) {
    processBattle(orc);
}

void BattleVisitor::visit(Knight* knight) {
    processBattle(knight);
}

void BattleVisitor::visit(Bear* bear) {
    processBattle(bear);
}