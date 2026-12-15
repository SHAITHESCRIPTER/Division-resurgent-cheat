#pragma once
#include <string>
#include <vector>
#include <windows.h>
#include "sdk.h"

struct Settings {
    Off off;
    std::wstring procName = L"DivisionResurgence-Win64-Shipping.exe";
    std::string playerClasses = "DivisionCharacter,ResurgencePlayer";
    std::string aiClasses = "DivisionAI,Hostile";
    std::string lootClasses = "Loot,Container,Pickup";
    std::vector<std::string> boneNames = { "head","neck_01","spine_03","pelvis","foot_l","foot_r" };
    std::vector<int> boneIndices = { 6,5,4,1,60,61 };
    float maxHealth = 100.f;

    bool espEnabled = true, espBox = true, espSkeleton = true, espName = true;
    bool espHealth = true, espDistance = true, espLoot = false, espTeamCheck = true;
    float espMaxDist = 300.f;
    float colEnemy[4] = { 1.f, 0.25f, 0.25f, 1.f };
    float colTeam[4]  = { 0.3f, 0.8f, 1.f, 1.f };
    float colLoot[4]  = { 1.f, 0.85f, 0.2f, 1.f };

    bool aimEnabled = false, aimSilentWrite = false;
    int aimKey = VK_XBUTTON2, aimFov = 120, aimSmooth = 6, aimBone = 0;
    float aimMaxDist = 250.f;

    bool autoJump = false;
    bool showMenu = true;

    std::string patObjects = "48 8B 05 ?? ?? ?? ?? 48 8B 88 ?? ?? ?? ?? 48 85 C9 74";
    std::string patNames = "48 8D 05 ?? ?? ?? ?? EB ?? 48 8D 15";
    uintptr_t rvaObjects = 0, rvaNames = 0;
};

extern Settings cfg;
void cfgLoad(const char* path);
void cfgSave(const char* path);
