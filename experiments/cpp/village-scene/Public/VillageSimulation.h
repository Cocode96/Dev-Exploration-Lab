#pragma once
#include <DirectXMath.h>
#include <array>
#include <cstdint>

namespace Village
{
class VillageSimulation final
{
public:
    struct Actor
    {
        DirectX::XMFLOAT3 position{};
        float heading{}, phase{}, blend{}, speed{}, wait{}, distance{};
        int skin{}, stops{}, legs{};
        bool moving{};
        std::array<int, 4> route{};
        uint32_t random{};
        float progress{}, lane{}, cruise{}, until_rest{};
    };
    struct Camera
    {
        DirectX::XMFLOAT3 eye{}, target{};
    };
    VillageSimulation();
    void update(float delta);
    const std::array<Actor, 16>& actors() const { return m_actors; }
    static Camera camera(int mode, float time);
    static bool verify();
private:
    static float random(Actor& actor);
    static int next_node(Actor& actor, int current, int previous);
    static DirectX::XMFLOAT3 route_point(const Actor& actor, float t);
    static DirectX::XMFLOAT3 waypoint(int node, float lane);
    static void advance(Actor& actor, float delta);
    std::array<Actor, 16> m_actors;
};
}
