#pragma once
#include "memory.h"
#include "types.h"
#include <vector>

struct EspDrawItem {
    float left = 0.f;
    float top = 0.f;
    float right = 0.f;
    float bottom = 0.f;
    float feetX = 0.f;
    float feetY = 0.f;
    float distanceMeters = 0.f;
};

class FortniteEsp {
public:
    explicit FortniteEsp(const Memory& mem);

    // Reads game data and builds screen-space draw items.
    void Update(int screenWidth, int screenHeight);
    const std::vector<EspDrawItem>& Items() const { return m_items; }
    bool HasViewMatrix() const { return m_hasViewMatrix; }

private:
    bool ReadViewMatrix();
    bool WorldToScreen(const Vec3& world, Vec2& out) const;
    std::uintptr_t GetLocalPawn() const;
    int GetLocalTeam(std::uintptr_t localPawn) const;

    const Memory& m_mem;
    Matrix4x4 m_view{};
    bool m_hasViewMatrix = false;
    int m_width = 0;
    int m_height = 0;
    std::vector<EspDrawItem> m_items;
};
