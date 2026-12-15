#include "config.h"
#include <fstream>
#include <sstream>
#include <map>
#include <cstdlib>

Settings cfg;

static std::map<std::string, std::string> kv;
static uint32_t hx(const std::string& s) { return s.empty() ? 0u : (uint32_t)strtoul(s.c_str(), nullptr, 0); }

void cfgLoad(const char* path) {
    std::ifstream f(path);
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == ';' || line[0] == '[') continue;
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        kv[line.substr(0, eq)] = line.substr(eq + 1);
    }
    auto S = [&](const char* k, std::string& v) { auto i = kv.find(k); if (i != kv.end()) v = i->second; };
    auto H = [&](const char* k, uint32_t& v) { auto i = kv.find(k); if (i != kv.end()) v = hx(i->second); };
    auto B = [&](const char* k, bool& v) { auto i = kv.find(k); if (i != kv.end()) v = i->second == "1"; };
    auto F = [&](const char* k, float& v) { auto i = kv.find(k); if (i != kv.end()) v = (float)atof(i->second.c_str()); };

    H("UObject_Class", cfg.off.ObjClass);  H("UObject_Name", cfg.off.ObjName);
    H("UObject_Outer", cfg.off.ObjOuter);  H("Actor_Root", cfg.off.ActorRoot);
    H("Actor_Owner", cfg.off.ActorOwner);  H("Actor_Health", cfg.off.ActorHealth);
    H("Actor_Team", cfg.off.ActorTeam);    H("Char_bPressedJump", cfg.off.CharJump);
    H("Mesh_BoneArray", cfg.off.MeshBoneArray); H("Mesh_C2W", cfg.off.MeshC2W);
    H("Mesh_BoneNames", cfg.off.MeshBoneNames);
    H("PC_AcknowledgedPawn", cfg.off.PCAckPawn); H("PC_CameraManager", cfg.off.PCCamMgr);
    H("PC_ControlRotation", cfg.off.PCCtrlRot); H("Cam_CameraCache", cfg.off.CamCache);
    H("POV_Location", cfg.off.POVLoc); H("POV_Rotation", cfg.off.POVRot); H("POV_FOV", cfg.off.POVFov);

    auto i2 = kv.find("ProcessName");
    if (i2 != kv.end()) cfg.procName = std::wstring(i2->second.begin(), i2->second.end());
    S("PlayerClasses", cfg.playerClasses); S("AIClasses", cfg.aiClasses);
    S("LootClasses", cfg.lootClasses);
    S("PatternGObjects", cfg.patObjects);  S("PatternGNames", cfg.patNames);
    H("RVA_GObjects", (uint32_t&)cfg.rvaObjects); H("RVA_GNames", (uint32_t&)cfg.rvaNames);

    auto split = [](const std::string& s, char d) {
        std::vector<std::string> out; std::stringstream ss(s); std::string t;
        while (std::getline(ss, t, d)) if (!t.empty()) out.push_back(t);
        return out;
    };
    auto bi = kv.find("BoneNames"); if (bi != kv.end()) cfg.boneNames = split(bi->second, ',');
    auto ii = kv.find("BoneIndices"); if (ii != kv.end()) {
        cfg.boneIndices.clear();
        for (auto& s : split(ii->second, ',')) cfg.boneIndices.push_back(atoi(s.c_str()));
    }
    auto mh = kv.find("MaxHealth"); if (mh != kv.end()) cfg.maxHealth = (float)atof(mh->second.c_str());

    B("ESP_Enabled", cfg.espEnabled); B("ESP_Box", cfg.espBox); B("ESP_Skeleton", cfg.espSkeleton);
    B("ESP_Name", cfg.espName); B("ESP_Health", cfg.espHealth); B("ESP_Distance", cfg.espDistance);
    B("ESP_Loot", cfg.espLoot); B("ESP_TeamCheck", cfg.espTeamCheck);
    F("ESP_MaxDist", cfg.espMaxDist); F("Aimbot_MaxDist", cfg.aimMaxDist);
    B("Aimbot_Enabled", cfg.aimEnabled); B("Aimbot_WriteCtrlRot", cfg.aimSilentWrite);
    B("AutoJump", cfg.autoJump);
    auto ak = kv.find("Aimbot_Key"); if (ak != kv.end()) cfg.aimKey = atoi(ak->second.c_str());
    auto af = kv.find("Aimbot_FOV"); if (af != kv.end()) cfg.aimFov = atoi(af->second.c_str());
    auto as = kv.find("Aimbot_Smooth"); if (as != kv.end()) cfg.aimSmooth = atoi(as->second.c_str());
    auto ab = kv.find("Aimbot_Bone"); if (ab != kv.end()) cfg.aimBone = atoi(ab->second.c_str());
}

void cfgSave(const char* path) {
    std::ofstream f(path);
    f << "; offsets retuned after a patch go here\n";
    f << std::hex << std::showbase;
    f << "UObject_Class=" << cfg.off.ObjClass << "\nUObject_Name=" << cfg.off.ObjName << "\n";
    f << "UObject_Outer=" << cfg.off.ObjOuter << "\nActor_Root=" << cfg.off.ActorRoot << "\n";
    f << "Actor_Owner=" << cfg.off.ActorOwner << "\nActor_Health=" << cfg.off.ActorHealth << "\n";
    f << "Actor_Team=" << cfg.off.ActorTeam << "\nChar_bPressedJump=" << cfg.off.CharJump << "\n";
    f << "Mesh_BoneArray=" << cfg.off.MeshBoneArray << "\nMesh_C2W=" << cfg.off.MeshC2W << "\n";
    f << "Mesh_BoneNames=" << cfg.off.MeshBoneNames << "\n";
    f << "PC_AcknowledgedPawn=" << cfg.off.PCAckPawn << "\nPC_CameraManager=" << cfg.off.PCCamMgr << "\n";
    f << "PC_ControlRotation=" << cfg.off.PCCtrlRot << "\nCam_CameraCache=" << cfg.off.CamCache << "\n";
    f << "POV_Location=" << cfg.off.POVLoc << "\nPOV_Rotation=" << cfg.off.POVRot << "\nPOV_FOV=" << cfg.off.POVFov << "\n";
    f << std::dec;
    f << "Aimbot_Key=" << cfg.aimKey << "\nAimbot_FOV=" << cfg.aimFov << "\n";
    f << "Aimbot_Smooth=" << cfg.aimSmooth << "\nAimbot_Bone=" << cfg.aimBone << "\n";
    f << "Aimbot_Enabled=" << cfg.aimEnabled << "\nAimbot_WriteCtrlRot=" << cfg.aimSilentWrite << "\n";
    f << "AutoJump=" << cfg.autoJump << "\nESP_Enabled=" << cfg.espEnabled << "\n";
    f << "ESP_Loot=" << cfg.espLoot << "\nESP_MaxDist=" << cfg.espMaxDist << "\n";
}
