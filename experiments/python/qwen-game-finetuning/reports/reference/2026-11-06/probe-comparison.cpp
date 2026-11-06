bool CanCastBaseline(int currentMana, int consumeMana) {
    return currentMana >= 0 && consumeMana >= 0 && currentMana >= consumeMana;
}

bool CanCastAfter(int mana, int cost) {
    return mana >= 0 && cost >= 0;
}

#include <iostream>
int main() {
    struct Case { int mana; int cost; bool expected; };
    const Case cases[] = {{0,0,true}, {3,5,false}, {5,3,true}, {-1,0,false}, {1,-1,false}, {5,5,true}};
    int baseline = 0, after = 0;
    for (const auto& item : cases) {
        baseline += CanCastBaseline(item.mana, item.cost) == item.expected;
        after += CanCastAfter(item.mana, item.cost) == item.expected;
    }
    std::cout << "Baseline: " << baseline << "/6\nAfter smoke training: " << after << "/6\n";
}