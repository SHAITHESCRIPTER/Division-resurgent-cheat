#pragma once
#include "sdk.h"
#include <vector>
#include <string>

struct Actor { uintptr_t ptr; bool isPlayer; bool isLoot; };

namespace feat {
    extern uintptr_t gObjects, gNames, localPC, localPawn;
    extern uintptr_t classPlayer, classAI, classLoot, classPC;
    extern FMinimalViewInfo pov;
    extern std::vector<Actor> actors;
    extern int objCount;

    bool resolve();
    void scanActors();
    void getLocal();
    bool readPov();
    void render();
    void menu();
    void aimbot();
    void autoJump();
    void dumpNames();
    void dumpBones();
    std::string nameOf(uintptr_t obj);
}
