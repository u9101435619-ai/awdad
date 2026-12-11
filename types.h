#pragma once
#include <cstdint>
#include <cmath>

struct Vec2 { float x=0.f, y=0.f; };
struct Vec3 {
    float x=0.f, y=0.f, z=0.f;
    Vec3 operator+(const Vec3& o) const { return {x+o.x,y+o.y,z+o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x-o.x,y-o.y,z-o.z}; }
    float Distance(const Vec3& o) const { float dx=x-o.x,dy=y-o.y,dz=z-o.z; return std::sqrt(dx*dx+dy*dy+dz*dz); }
};
struct Vec4 { float x=0.f,y=0.f,z=0.f,w=0.f; };
struct Matrix4x4 {
    float m[4][4]{};
    Vec4 Transform(const Vec3& p) const {
        Vec4 out{};
        out.x = p.x*m[0][0] + p.y*m[1][0] + p.z*m[2][0] + m[3][0];
        out.y = p.x*m[0][1] + p.y*m[1][1] + p.z*m[2][1] + m[3][1];
        out.z = p.x*m[0][2] + p.y*m[1][2] + p.z*m[2][2] + m[3][2];
        out.w = p.x*m[0][3] + p.y*m[1][3] + p.z*m[2][3] + m[3][3];
        return out;
    }
};
