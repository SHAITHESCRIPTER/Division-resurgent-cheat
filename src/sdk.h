#pragma once
#include <cmath>
#include <cstdint>
#include <string>

struct FVector {
    float X{}, Y{}, Z{};
    FVector operator-(const FVector& o) const { return {X-o.X, Y-o.Y, Z-o.Z}; }
    float Dist(const FVector& o) const { FVector d = *this - o; return sqrtf(d.X*d.X + d.Y*d.Y + d.Z*d.Z); }
};
struct FRotator { float Pitch{}, Yaw{}, Roll{}; };
struct FQuat { float X{}, Y{}, Z{}, W{}; };
struct FTransform { FQuat Rot; FVector Trans; FVector Scale; };
struct FName { int32_t Index{}; int32_t Number{}; };
struct FMinimalViewInfo { FVector Location; FRotator Rotation; float FOV; float DesiredFOV; };

struct Off {
    uint32_t ObjClass = 0x10, ObjName = 0x18, ObjOuter = 0x20;
    uint32_t ActorRoot = 0x1B8, ActorOwner = 0x1B0;
    uint32_t ActorHealth = 0x0, ActorTeam = 0x0, CharJump = 0x1A0;
    uint32_t MeshBoneArray = 0x620, MeshC2W = 0x1B0, MeshBoneNames = 0x0;
    uint32_t PCAckPawn = 0x2E0, PCCamMgr = 0x358, PCCtrlRot = 0x2B8;
    uint32_t CamCache = 0x1B0;
    uint32_t POVLoc = 0x10, POVRot = 0x1C, POVFov = 0x28;
};

inline FVector TransformPos(const FTransform& t, const FVector& v) {
    FVector q{t.Rot.X, t.Rot.Y, t.Rot.Z};
    FVector a = { q.Y*v.Z - q.Z*v.Y + t.Rot.W*v.X,
                  q.Z*v.X - q.X*v.Z + t.Rot.W*v.Y,
                  q.X*v.Y - q.Y*v.X + t.Rot.W*v.Z };
    FVector b = { q.Y*a.Z - q.Z*a.Y, q.Z*a.X - q.X*a.Z, q.X*a.Y - q.Y*a.X };
    return { a.X*2.f*t.Rot.W - b.X + t.Trans.X,
             a.Y*2.f*t.Rot.W - b.Y + t.Trans.Y,
             a.Z*2.f*t.Rot.W - b.Z + t.Trans.Z };
}

inline FRotator ToRotator(const FVector& d) {
    return { (float)(atan2(-d.Z, sqrt(d.X*d.X + d.Y*d.Y)) * 180.0 / M_PI),
             (float)(atan2(d.Y, d.X) * 180.0 / M_PI), 0.f };
}
inline float NormDeg(float a) { while (a > 180.f) a -= 360.f; while (a < -180.f) a += 360.f; return a; }
