#include "features.h"
#include "mem.h"
#include "config.h"
#include "overlay.h"
#include <imgui.h>
#include <fstream>
#include <unordered_map>
#include <algorithm>

namespace feat {
    uintptr_t gObjects, gNames, localPC, localPawn;
    uintptr_t classPlayer, classAI, classLoot, classPC;
    FMinimalViewInfo pov;
    std::vector<Actor> actors;
    int objCount = 0;
    static std::unordered_map<uintptr_t, std::string> nameCache;
    static std::string nameOfIndex(int32_t);

    std::string nameOf(uintptr_t obj) {
        if (!obj) return {};
        auto it = nameCache.find(obj);
        if (it != nameCache.end()) return it->second;
        FName fn = mem::read<FName>(obj + cfg.off.ObjName);
        std::string out = fn.Index ? nameOfIndex(fn.Index) : std::string{};
        if (out.size() < 128) nameCache[obj] = out;
        return out;
    }

    static std::string nameOfIndex(int32_t idx) {
        if (!gNames || idx <= 0) return {};
        uintptr_t block = mem::read<uintptr_t>(gNames + 0x18 + (size_t)(idx >> 16) * 8);
        if (!block) return {};
        uint16_t hdr = mem::read<uint16_t>(block + 2 * (idx & 0xFFFF));
        int len = hdr >> 6;
        if (!len || len > 200) return {};
        std::string s((size_t)len, '\0');
        if (!mem::readBuf(block + 2 * (idx & 0xFFFF) + 2, s.data(), (size_t)len)) return {};
        return s;
    }

    static uintptr_t itemAt(int i) {
        if (!gObjects) return 0;
        uintptr_t chunks = mem::read<uintptr_t>(gObjects + 0x10);
        if (!chunks) return 0;
        uintptr_t chunk = mem::read<uintptr_t>(chunks + (size_t)(i / 0x10000) * 8);
        if (!chunk) return 0;
        return mem::read<uintptr_t>(chunk + (size_t)(i % 0x10000) * 0x18);
    }

    static uintptr_t findClass(const std::string& list) {
        std::vector<std::string> want; std::string cur;
        for (char c : list) { if (c == ',') { want.push_back(cur); cur.clear(); } else cur += c; }
        if (!cur.empty()) want.push_back(cur);
        for (auto& w : want) {
            if (w.empty()) continue;
            for (int i = 0; i < objCount && i < 600000; ++i) {
                uintptr_t o = itemAt(i);
                if (!o) continue;
                if (nameOf(o).find(w) == std::string::npos) continue;
                uintptr_t cls = mem::read<uintptr_t>(o + cfg.off.ObjClass);
                if (!cls || cls == o) continue;
                if (!mem::read<uintptr_t>(cls + 0x30)) continue;
                return o;
            }
        }
        return 0;
    }

    bool resolve() {
        objCount = 0; nameCache.clear();
        uintptr_t a = cfg.rvaObjects ? mem::base + cfg.rvaObjects : 0;
        if (!a) {
            uintptr_t hit = mem::scan(cfg.patObjects);
            if (!hit) return false;
            a = mem::resolveRip(hit, 3, 7);
        }
        auto plausible = [](uintptr_t p) {
            if (!p) return false;
            int32_t n = mem::read<int32_t>(p + 0x14);
            return n > 1000 && n < 8000000 && mem::read<uintptr_t>(p) != 0;
        };
        uintptr_t cand = mem::read<uintptr_t>(a);
        gObjects = plausible(cand) ? cand : a;
        int32_t num = mem::read<int32_t>(gObjects + 0x14);
        objCount = (num > 0 && num < 8000000) ? num : 0;
        if (!objCount) return false;

        uintptr_t n = cfg.rvaNames ? mem::base + cfg.rvaNames : 0;
        if (!n) {
            uintptr_t hit = mem::scan(cfg.patNames);
            if (!hit) return false;
            n = mem::resolveRip(hit, 3, 7);
        }
        uintptr_t nc = mem::read<uintptr_t>(n);
        gNames = (nc && mem::read<uintptr_t>(nc + 0x18)) ? nc : n;
        if (!mem::read<uintptr_t>(gNames + 0x18)) return false;

        classPlayer = findClass(cfg.playerClasses);
        classAI     = findClass(cfg.aiClasses);
        classLoot   = findClass(cfg.lootClasses);
        classPC     = findClass("PlayerController");
        return classPlayer || classAI;
    }

    void scanActors() {
        actors.clear();
        if (!gObjects || !objCount) return;
        uintptr_t chunks = mem::read<uintptr_t>(gObjects + 0x10);
        if (!chunks) return;
        std::vector<uint8_t> ibuf(0x10000 * 0x18);
        int cn = (objCount + 0xFFFF) / 0x10000;
        for (int c = 0; c < cn; ++c) {
            uintptr_t chunk = mem::read<uintptr_t>(chunks + (size_t)c * 8);
            if (!chunk) continue;
            if (!mem::readBuf(chunk, ibuf.data(), ibuf.size())) continue;
            for (int k = 0; k < 0x10000; ++k) {
                uintptr_t obj = *(uintptr_t*)(ibuf.data() + (size_t)k * 0x18);
                if (!obj) continue;
                uintptr_t cls = mem::read<uintptr_t>(obj + cfg.off.ObjClass);
                if (!cls) continue;
                bool p = cls == classPlayer, ai = cls == classAI, l = cls == classLoot;
                if (!p && !ai && !l) continue;
                actors.push_back({ obj, p, l });
            }
        }
    }

    void getLocal() {
        localPC = 0; localPawn = 0;
        for (int i = 0; i < objCount; ++i) {
            uintptr_t o = itemAt(i);
            if (!o) continue;
            if (mem::read<uintptr_t>(o + cfg.off.ObjClass) != classPC) continue;
            uintptr_t pawn = mem::read<uintptr_t>(o + cfg.off.PCAckPawn);
            uintptr_t cam  = mem::read<uintptr_t>(o + cfg.off.PCCamMgr);
            if (pawn && cam) { localPC = o; localPawn = pawn; return; }
        }
    }

    bool readPov() {
        if (!localPC) return false;
        uintptr_t cam = mem::read<uintptr_t>(localPC + cfg.off.PCCamMgr);
        if (!cam) return false;
        uintptr_t cache = cam + cfg.off.CamCache;
        pov.Location = mem::read<FVector>(cache + cfg.off.POVLoc);
        pov.Rotation = mem::read<FRotator>(cache + cfg.off.POVRot);
        pov.FOV      = mem::read<float>(cache + cfg.off.POVFov);
        if (pov.FOV < 10.f || pov.FOV > 170.f) pov.FOV = 90.f;
        return pov.Location.X != 0.f || pov.Location.Y != 0.f;
    }

    static bool w2s(const FVector& w, ImVec2& out, ImVec2 sz) {
        FVector d = w - pov.Location;
        float p = pov.Rotation.Pitch * (float)M_PI / 180.f;
        float y = pov.Rotation.Yaw   * (float)M_PI / 180.f;
        float sp = sinf(p), cp = cosf(p), sy = sinf(y), cy = cosf(y);
        FVector t;
        t.X = d.Y * sp - d.X * cp;
        t.Y = d.X * sp + d.Y * cp;
        t.Z = d.Z * cp - d.X * sp * sy - d.Y * sp * cy;
        if (t.Z < 1.f) return false;
        float f = (sz.x * 0.5f) / tanf(pov.FOV * (float)M_PI / 360.f);
        out.x = sz.x * 0.5f + t.X * f / t.Z;
        out.y = sz.y * 0.5f - t.Y * f / t.Z;
        return out.x > -200 && out.y > -200 && out.x < sz.x + 200 && out.y < sz.y + 200;
    }

    static uintptr_t meshOf(uintptr_t actor) {
        uintptr_t root = mem::read<uintptr_t>(actor + cfg.off.ActorRoot);
        if (!root) return 0;
        for (int i = 0; i < 0x40; i += 8) {
            uintptr_t c = mem::read<uintptr_t>(root + i);
            if (c && mem::read<uintptr_t>(c + cfg.off.MeshBoneArray)) return c;
        }
        return root;
    }

    static bool bonePos(uintptr_t actor, int idx, FVector& out) {
        uintptr_t mesh = meshOf(actor);
        if (!mesh) return false;
        uintptr_t arr = mem::read<uintptr_t>(mesh + cfg.off.MeshBoneArray);
        int32_t cnt = mem::read<int32_t>(mesh + cfg.off.MeshBoneArray + 8);
        if (!arr || idx < 0 || idx >= cnt) return false;
        FTransform bone = mem::read<FTransform>(arr + (size_t)idx * 0x30);
        FTransform c2w  = mem::read<FTransform>(mesh + cfg.off.MeshC2W);
        out = TransformPos(c2w, bone.Trans);
        return true;
    }

    static float healthOf(uintptr_t actor) {
        if (!cfg.off.ActorHealth) return 1.f;
        float h = mem::read<float>(actor + cfg.off.ActorHealth);
        if (h <= 0.f || h > 100000.f) return -1.f;
        return std::clamp(h / cfg.maxHealth, 0.f, 1.f);
    }

    static int teamOf(uintptr_t actor) {
        if (!cfg.off.ActorTeam) return -1;
        return mem::read<int32_t>(actor + cfg.off.ActorTeam);
    }

    void render() {
        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        ImVec2 sz = ImGui::GetIO().DisplaySize;
        ImVec2 center(sz.x * 0.5f, sz.y * 0.5f);

        if (cfg.aimEnabled) {
            ImU32 c = ImGui::GetColorU32(ImVec4(1, 1, 1, 0.35f));
            dl->AddCircle(center, (float)cfg.aimFov, c, 64, 1.2f);
        }
        if (!cfg.espEnabled) return;

        int myTeam = localPawn ? teamOf(localPawn) : -1;

        for (auto& a : actors) {
            if (a.ptr == localPawn) continue;
            bool isLoot = a.isLoot;
            if (isLoot && !cfg.espLoot) continue;

            bool friendly = (myTeam >= 0 && teamOf(a.ptr) == myTeam && !isLoot);
            if (friendly && !cfg.espTeamCheck) continue;

            FVector feet, head;
            if (!bonePos(a.ptr, 0, feet)) continue;
            float dist = pov.Location.Dist(feet) / 100.f;
            if (dist > cfg.espMaxDist) continue;
            if (!bonePos(a.ptr, cfg.boneIndices.empty() ? 0 : cfg.boneIndices[0], head)) head = feet;

            ImVec2 sHead, sFeet;
            if (!w2s(head, sHead, sz) || !w2s(feet, sFeet, sz)) continue;

            const float* col = isLoot ? cfg.colLoot : (friendly ? cfg.colTeam : cfg.colEnemy);
            ImU32 c = ImGui::GetColorU32(ImVec4(col[0], col[1], col[2], col[3]));

            float h = sFeet.y - sHead.y;
            if (h < 4.f) h = 4.f;
            float w = h * 0.42f;

            if (isLoot) {
                dl->AddCircle(ImVec2(sHead.x, (sHead.y + sFeet.y) * 0.5f), 6.f, c, 12, 1.6f);
                continue;
            }
            if (cfg.espBox)
                dl->AddRect(ImVec2(sHead.x - w / 2, sHead.y), ImVec2(sHead.x + w / 2, sFeet.y), c, 0, 0, 1.4f);

            if (cfg.espSkeleton) {
                for (size_t i = 1; i < cfg.boneIndices.size(); ++i) {
                    FVector b1, b2;
                    if (!bonePos(a.ptr, cfg.boneIndices[i - 1], b1)) continue;
                    if (!bonePos(a.ptr, cfg.boneIndices[i], b2)) continue;
                    ImVec2 p1, p2;
                    if (w2s(b1, p1, sz) && w2s(b2, p2, sz)) dl->AddLine(p1, p2, c, 1.2f);
                }
            }
            if (cfg.espHealth) {
                float hp = healthOf(a.ptr);
                if (hp >= 0) {
                    ImU32 hc = hp > 0.5f ? IM_COL32(90, 230, 90, 220)
                             : hp > 0.25f ? IM_COL32(230, 200, 60, 220)
                             : IM_COL32(230, 70, 70, 220);
                    dl->AddRectFilled(ImVec2(sHead.x - w / 2 - 5, sFeet.y - h), ImVec2(sHead.x - w / 2 - 2, sFeet.y), IM_COL32(0, 0, 0, 160));
                    dl->AddRectFilled(ImVec2(sHead.x - w / 2 - 5, sFeet.y - h * hp), ImVec2(sHead.x - w / 2 - 2, sFeet.y), hc);
                }
            }
            if (cfg.espName) dl->AddText(ImVec2(sHead.x - w / 2, sHead.y - 13), c, nameOf(a.ptr).c_str());
            if (cfg.espDistance) dl->AddText(ImVec2(sHead.x - 12, sFeet.y + 1), c, (std::to_string((int)dist) + "m").c_str());
        }
    }

    static void mouseMove(float dx, float dy) {
        INPUT in{};
        in.type = INPUT_MOUSE;
        in.mi.dx = (LONG)lroundf(dx);
        in.mi.dy = (LONG)lroundf(dy);
        in.mi.dwFlags = MOUSEEVENTF_MOVE;
        SendInput(1, &in, sizeof(INPUT));
    }

    void aimbot() {
        if (!cfg.aimEnabled || !localPawn || !localPC) return;
        if (!(GetAsyncKeyState(cfg.aimKey) & 0x8000)) return;

        ImVec2 sz = ImGui::GetIO().DisplaySize;
        ImVec2 center(sz.x * 0.5f, sz.y * 0.5f);
        int myTeam = teamOf(localPawn);

        float best = (float)cfg.aimFov;
        ImVec2 bestPt{};
        bool found = false;

        for (auto& a : actors) {
            if (a.isLoot || a.ptr == localPawn) continue;
            if (cfg.espTeamCheck && myTeam >= 0 && teamOf(a.ptr) == myTeam) continue;
            int bi = cfg.aimBone < (int)cfg.boneIndices.size() ? cfg.boneIndices[cfg.aimBone] : 0;
            FVector b;
            if (!bonePos(a.ptr, bi, b)) continue;
            if (pov.Location.Dist(b) / 100.f > cfg.aimMaxDist) continue;
            ImVec2 sp;
            if (!w2s(b, sp, sz)) continue;
            float d = hypotf(sp.x - center.x, sp.y - center.y);
            if (d < best) { best = d; bestPt = sp; found = true; }
        }
        if (!found) return;

        float sm = (float)std::max(cfg.aimSmooth, 1);
        mouseMove((bestPt.x - center.x) / sm, (bestPt.y - center.y) / sm);

        if (cfg.aimSilentWrite && cfg.off.PCCtrlRot) {
            FVector b;
            if (bonePos(localPawn, cfg.boneIndices.empty() ? 0 : cfg.boneIndices[0], b)) {
                FRotator want = ToRotator(b - pov.Location);
                FRotator cur = mem::read<FRotator>(localPC + cfg.off.PCCtrlRot);
                FRotator out{ cur.Pitch + NormDeg(want.Pitch - cur.Pitch) / sm,
                              cur.Yaw + NormDeg(want.Yaw - cur.Yaw) / sm, 0.f };
                mem::write<FRotator>(localPC + cfg.off.PCCtrlRot, out);
            }
        }
    }

    void autoJump() {
        if (!cfg.autoJump || !localPawn || !cfg.off.CharJump) return;
        if (!mem::read<uint8_t>(localPawn + cfg.off.CharJump))
            mem::write<uint8_t>(localPawn + cfg.off.CharJump, 1);
    }

    void dumpNames() {
        std::ofstream f("names.txt");
        for (int i = 1; i < 500000; ++i) {
            std::string n = nameOfIndex(i);
            if (n.size() > 1) f << i << " " << n << "\n";
        }
    }

    void dumpBones() {
        if (!localPawn || !cfg.off.MeshBoneNames) return;
        uintptr_t mesh = meshOf(localPawn);
        if (!mesh) return;
        uintptr_t arr = mem::read<uintptr_t>(mesh + cfg.off.MeshBoneNames);
        int32_t cnt = mem::read<int32_t>(mesh + cfg.off.MeshBoneNames + 8);
        if (!arr || cnt <= 0 || cnt > 1024) return;
        std::ofstream f("bones.txt");
        for (int i = 0; i < cnt; ++i) {
            FName fn = mem::read<FName>(arr + (size_t)i * 8);
            f << i << " " << nameOfIndex(fn.Index) << "\n";
        }
    }

    void menu() {
        if (!cfg.showMenu) return;
        ImGui::SetNextWindowSize(ImVec2(430, 620), ImGuiCond_FirstUseEver);
        ImGui::Begin("Division Resurgence", nullptr, ImGuiWindowFlags_NoCollapse);
        ImGui::Text("GObjects: 0x%llX   Names: 0x%llX", (unsigned long long)gObjects, (unsigned long long)gNames);
        ImGui::Text("Objects: %d   Actors: %zu", objCount, actors.size());
        ImGui::Text("LocalPC: 0x%llX  Pawn: 0x%llX", (unsigned long long)localPC, (unsigned long long)localPawn);
        ImGui::Separator();

        if (ImGui::CollapsingHeader("ESP", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Checkbox("Enable", &cfg.espEnabled);
            ImGui::Checkbox("Box", &cfg.espBox); ImGui::SameLine();
            ImGui::Checkbox("Skeleton", &cfg.espSkeleton);
            ImGui::Checkbox("Name", &cfg.espName); ImGui::SameLine();
            ImGui::Checkbox("Health", &cfg.espHealth);
            ImGui::Checkbox("Distance", &cfg.espDistance); ImGui::SameLine();
            ImGui::Checkbox("Loot", &cfg.espLoot);
            ImGui::Checkbox("Skip teammates", &cfg.espTeamCheck);
            ImGui::SliderFloat("Max dist (m)", &cfg.espMaxDist, 10, 800);
        }
        if (ImGui::CollapsingHeader("Aimbot", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Checkbox("Enable (hold X2)", &cfg.aimEnabled);
            ImGui::Checkbox("Also write ControlRotation", &cfg.aimSilentWrite);
            ImGui::SliderInt("FOV (px)", &cfg.aimFov, 10, 500);
            ImGui::SliderInt("Smooth", &cfg.aimSmooth, 1, 40);
            ImGui::SliderInt("Bone slot", &cfg.aimBone, 0, (int)cfg.boneIndices.size() - 1);
            ImGui::SliderFloat("Max dist (m)", &cfg.aimMaxDist, 10, 500);
        }
        if (ImGui::CollapsingHeader("Movement")) ImGui::Checkbox("Auto jump", &cfg.autoJump);
        if (ImGui::CollapsingHeader("Debug")) {
            if (ImGui::Button("Dump names.txt")) dumpNames();
            ImGui::SameLine();
            if (ImGui::Button("Dump bones.txt")) dumpBones();
            if (ImGui::Button("Save config")) cfgSave("DivResOverlay.ini");
            if (ImGui::Button("Re-resolve globals")) resolve();
        }
        ImGui::Separator();
        ImGui::TextDisabled("INSERT menu | END save+exit");
        ImGui::End();
    }
}
