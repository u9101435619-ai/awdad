#include "esp.h"
#include "offsets.h"
#include "config.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace { constexpr float kCmToMeters = 0.01f; }

FortniteEsp::FortniteEsp(const Memory& mem) : m_mem(mem) {}

bool FortniteEsp::ReadViewMatrix() {
    m_hasViewMatrix = false;
    if (offsets::ViewProjection == 0) return false;
    const auto mat = m_mem.Read<Matrix4x4>(m_mem.Base() + offsets::ViewProjection);
    if (!mat) return false;
    m_view = *mat;
    m_hasViewMatrix = true;
    return true;
}

std::uintptr_t FortniteEsp::GetLocalPawn() const {
    if (offsets::GWorld == 0) return 0;
    const auto uworld = m_mem.Read<std::uintptr_t>(m_mem.Base() + offsets::GWorld);
    if (!uworld) return 0;
    const auto gi = m_mem.Read<std::uintptr_t>(*uworld + offsets::GameInstance);
    if (!gi) return 0;
    const auto lpList = m_mem.Read<std::uintptr_t>(*gi + offsets::LocalPlayers);
    if (!lpList) return 0;
    const auto lp = m_mem.Read<std::uintptr_t>(*lpList + offsets::LocalPlayer);
    if (!lp) return 0;
    const auto pc = m_mem.Read<std::uintptr_t>(*lp + offsets::PlayerController);
    if (!pc) return 0;
    return m_mem.Read<std::uintptr_t>(*pc + offsets::AcknowledgedPawn).value_or(0);
}

int FortniteEsp::GetLocalTeam(std::uintptr_t localPawn) const {
    if (!localPawn) return -1;
    const auto ps = m_mem.Read<std::uintptr_t>(localPawn + offsets::PlayerState);
    if (!ps) return -1;
    const auto team = m_mem.Read<std::int32_t>(*ps + offsets::TeamIndex);
    return team ? static_cast<int>(*team) : -1;
}

bool FortniteEsp::WorldToScreen(const Vec3& world, Vec2& out) const {
    const Vec4 clip = m_view.Transform(world);
    if (clip.w <= 0.1f) return false;
    const float invW = 1.0f / clip.w;
    const float ndcX = clip.x * invW;
    const float ndcY = clip.y * invW;
    out.x = (m_width * 0.5f) + (ndcX * m_width * 0.5f);
    out.y = (m_height * 0.5f) - (ndcY * m_height * 0.5f);
    if (out.x < -200.f || out.x > m_width + 200.f || out.y < -200.f || out.y > m_height + 200.f) return false;
    return true;
}

void FortniteEsp::Update(int screenWidth, int screenHeight) {
    m_items.clear();
    m_width = screenWidth; m_height = screenHeight;
    if (!m_mem.IsAttached() || screenWidth <= 0 || screenHeight <= 0) return;
    if (offsets::GWorld == 0) return;
    if (!ReadViewMatrix()) return;

    const auto uworld = m_mem.Read<std::uintptr_t>(m_mem.Base() + offsets::GWorld);
    if (!uworld) return;
    const auto level = m_mem.Read<std::uintptr_t>(*uworld + offsets::PersistentLevel);
    if (!level) return;
    const auto actors = m_mem.Read<std::uintptr_t>(*level + offsets::ActorArray);
    const auto countOpt = m_mem.Read<std::int32_t>(*level + offsets::ActorCount);
    if (!actors || !countOpt || *countOpt <= 0) return;

    const std::uintptr_t localPawn = GetLocalPawn();
    const int localTeam = GetLocalTeam(localPawn);

    Vec3 localPos{};
    if (localPawn) {
        if (const auto localRoot = m_mem.Read<std::uintptr_t>(localPawn + offsets::RootComponent)) {
            if (const auto pos = m_mem.Read<Vec3>(*localRoot + offsets::RelativeLocation)) localPos = *pos;
        }
    }

    const int count = std::min<int>(*countOpt, 2048);
    m_items.reserve(static_cast<std::size_t>(count));

    for (int i = 0; i < count; ++i) {
        const auto actor = m_mem.Read<std::uintptr_t>(*actors + static_cast<std::uintptr_t>(i) * sizeof(std::uintptr_t));
        if (!actor || *actor == 0 || *actor == localPawn) continue;

        // Basic character filter: mesh + playerstate present
        const auto mesh = m_mem.Read<std::uintptr_t>(*actor + offsets::Mesh);
        if (!mesh || *mesh == 0) continue;
        const auto ps = m_mem.Read<std::uintptr_t>(*actor + offsets::PlayerState);
        if (!ps || *ps == 0) continue;

        int team = -1;
        if (const auto t = m_mem.Read<std::int32_t>(*ps + offsets::TeamIndex)) team = static_cast<int>(*t);
        if (config::kTeamCheck && localTeam >= 0 && team >= 0 && team == localTeam) continue;

        const auto root = m_mem.Read<std::uintptr_t>(*actor + offsets::RootComponent);
        if (!root || *root == 0) continue;
        const auto feetPos = m_mem.Read<Vec3>(*root + offsets::RelativeLocation);
        if (!feetPos) continue;

        Vec3 headPos = *feetPos;
        headPos.z += 85.0f; // simple head estimate; for bone-based head read mesh bones per patch

        const float distM = localPawn ? (localPos.Distance(*feetPos) * kCmToMeters) : 0.0f;
        if (config::kMaxDistanceMeters > 0.0f && distM > config::kMaxDistanceMeters) continue;

        Vec2 feetScreen{}, headScreen{};
        if (!WorldToScreen(*feetPos, feetScreen)) continue;
        if (!WorldToScreen(headPos, headScreen)) { headScreen = feetScreen; headScreen.y -= 60.0f; }

        const float h = std::fabs(feetScreen.y - headScreen.y);
        if (h < 4.0f || h > m_height * 1.5f) continue;
        const float w = h * 0.45f;

        EspDrawItem item{};
        item.left = headScreen.x - w * 0.5f;
        item.right = headScreen.x + w * 0.5f;
        item.top = headScreen.y;
        item.bottom = feetScreen.y;
        item.feetX = feetScreen.x;
        item.feetY = feetScreen.y;
        item.distanceMeters = distM;
        m_items.push_back(item);
    }
}




