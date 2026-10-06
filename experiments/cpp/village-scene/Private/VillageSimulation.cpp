#include "VillageSimulation.h"
#include <algorithm>
#include <cmath>

namespace Village
{
using namespace DirectX;
using namespace std;

float VillageSimulation::random(Actor& a)
{
    a.random ^= a.random << 13;
    a.random ^= a.random >> 17;
    a.random ^= a.random << 5;
    return (a.random & 0xffffff) / float(0x1000000);
}

int VillageSimulation::next_node(Actor& a, int node, int previous)
{
    array<int, 4> choices{};
    int count = 0;
    auto add = [&](int n) { if (n != previous) choices[count++] = n; };
    if (node % 4 > 0) add(node - 1);
    if (node % 4 < 3) add(node + 1);
    if (node / 4 > 0) add(node - 4);
    if (node / 4 < 3) add(node + 4);
    return choices[min(count - 1, int(random(a) * count))];
}

XMFLOAT3 VillageSimulation::waypoint(int node, float lane)
{
    const float x[]{-24, -3.5f, 3.5f, 24}, z[]{-27, -9, 9, 27};
    return {x[node % 4] + lane, 0, z[node / 4] + lane};
}

XMFLOAT3 VillageSimulation::route_point(const Actor& a, float t)
{
    XMFLOAT3 p[4];
    for (int i = 0; i < 4; ++i) p[i] = waypoint(a.route[i], a.lane);
    // Short Hermite tangents round junctions while keeping the route near the road.
    auto tangent1 = (XMLoadFloat3(&p[2]) - XMLoadFloat3(&p[0])) * .22f;
    auto tangent2 = (XMLoadFloat3(&p[3]) - XMLoadFloat3(&p[1])) * .22f;
    XMFLOAT3 result;
    XMStoreFloat3(&result, XMVectorHermite(XMLoadFloat3(&p[1]), tangent1,
                                         XMLoadFloat3(&p[2]), tangent2, t));
    return result;
}

VillageSimulation::VillageSimulation()
{
    for (int i = 0; i < int(m_actors.size()); ++i)
    {
        auto& a = m_actors[i];
        a.random = 0x9e3779b9u * (i + 1);
        a.skin = 1 + i % 3;
        a.route[1] = i;
        a.route[0] = next_node(a, i, -1);
        a.route[2] = next_node(a, i, a.route[0]);
        a.route[3] = next_node(a, a.route[2], i);
        a.lane = (random(a) - .5f) * 1.2f;
        a.progress = .08f + random(a) * .82f;
        a.cruise = 1.4f + random(a) * 1.8f;
        a.speed = a.cruise;
        a.until_rest = 6 + random(a) * 22;
        a.phase = random(a) * 12;
        a.wait = i % 5 == 0 ? .6f + random(a) * 3 : 0;
        a.position = route_point(a, a.progress);
        auto ahead = route_point(a, a.progress + .001f);
        a.heading = atan2(ahead.x - a.position.x, ahead.z - a.position.z);
        a.moving = a.wait == 0;
        a.blend = a.moving ? 1.0f : 0.0f;
    }
}

void VillageSimulation::advance(Actor& a, float dt)
{
    if (a.wait > 0)
    {
        a.wait = max(0.0f, a.wait - dt);
        a.speed = 0;
        a.moving = false;
    }
    else
    {
        a.speed += (a.cruise - a.speed) * min(1.0f, dt * 3);
        const auto before = a.position;
        auto low = route_point(a, max(0.0f, a.progress - .001f));
        auto high = route_point(a, min(1.0f, a.progress + .001f));
        const float interval = min(1.0f, a.progress + .001f) - max(0.0f, a.progress - .001f);
        const float derivative = hypot(high.x - low.x, high.z - low.z) / interval;
        a.progress += a.speed * dt / max(derivative, 1.0f);
        a.until_rest -= dt;
        if (a.progress >= 1)
        {
            a.progress -= 1;
            a.route = {a.route[1], a.route[2], a.route[3], next_node(a, a.route[3], a.route[2])};
            ++a.legs;
            // Passing a junction normally continues without stopping. Each actor has its own rest clock.
            if (a.until_rest <= 0)
            {
                a.wait = .7f + random(a) * 3.8f;
                a.until_rest = 12 + random(a) * 32;
                a.cruise = 1.4f + random(a) * 1.8f;
                ++a.stops;
            }
        }
        a.position = route_point(a, a.progress);
        const float dx = a.position.x - before.x, dz = a.position.z - before.z;
        float travel = hypot(dx, dz);
        a.distance += travel;
        a.moving = travel > .000001f;
        if (a.moving) a.heading = atan2(dx, dz);
    }
    a.phase += dt * (a.moving ? max(.5f, a.speed / 2.4f) : 1.0f);
    a.blend = clamp(a.blend + (a.moving ? 1 : -1) * dt * 5, 0.0f, 1.0f);
}

void VillageSimulation::update(float delta)
{
    if (delta <= 0) return;
    // Substeps keep constant-distance traversal stable at low frame rates too.
    for (float left = min(delta, .2f); left > 0;)
    {
        float dt = min(left, 1.0f / 120);
        for (auto& a : m_actors) advance(a, dt);
        left -= dt;
    }
}

VillageSimulation::Camera VillageSimulation::camera(int mode, float time)
{
    static const XMFLOAT3 paths[3][8] = {
        {{0,23,-43},{28,24,-36},{43,23,0},{28,25,36},{0,24,43},{-28,23,36},{-43,24,0},{-28,24,-36}},
        {{2.8f,2.6f,-27},{2.8f,2.6f,-9},{2.8f,2.6f,9},{2.8f,2.6f,27},
         {-2.8f,2.6f,27},{-2.8f,2.6f,9},{-2.8f,2.6f,-9},{-2.8f,2.6f,-27}},
        {{-28,3,-9},{-18,3,-9},{-5,3,-9},{18,3,-9},{28,3,9},{5,3,9},{-18,3,9},{-28,3,9}}};
    mode = clamp(mode, 0, 2);
    auto sample_segment = [&](int track, float segment) {
        segment = min(segment, 7.999999f);
        int i = int(segment);
        XMFLOAT3 p;
        XMStoreFloat3(&p, XMVectorCatmullRom(XMLoadFloat3(&paths[track][(i+7)%8]), XMLoadFloat3(&paths[track][i]),
                     XMLoadFloat3(&paths[track][(i+1)%8]), XMLoadFloat3(&paths[track][(i+2)%8]), segment-i));
        return p;
    };
    // Arc-length lookup avoids slowing down at short turning segments and racing along long ones.
    static const auto distances = [&] {
        array<array<float,1025>,3> result{};
        for (int track=0;track<3;++track)
        {
            auto previous=sample_segment(track,0);
            for (int i=1;i<=1024;++i)
            {
                auto current=sample_segment(track,i/128.0f);
                float dx=current.x-previous.x, dy=current.y-previous.y, dz=current.z-previous.z;
                result[track][i]=result[track][i-1]+sqrt(dx*dx+dy*dy+dz*dz);
                previous=current;
            }
        }
        return result;
    }();
    auto sample = [&](float seconds) {
        const auto& lengths=distances[mode];
        const float distance=fmod(max(seconds,0.0f),8/.12f)/(8/.12f)*lengths.back();
        const int end=clamp(int(upper_bound(lengths.begin(),lengths.end(),distance)-lengths.begin()),1,1024);
        float fraction=(distance-lengths[end-1])/max(.000001f,lengths[end]-lengths[end-1]);
        return sample_segment(mode,(end-1+fraction)/128.0f);
    };
    Camera result{sample(time), {0, 5, 0}};
    if (mode == 1)
    {
        auto ahead = sample(time + .2f);
        float dx = ahead.x - result.eye.x, dz = ahead.z - result.eye.z;
        float length = max(.001f, hypot(dx,dz));
        result.target = {result.eye.x + dx / length * 12, result.eye.y - .15f, result.eye.z + dz / length * 12};
    }
    if (mode == 2) result.target = {0, 1.8f, 0};
    return result;
}

bool VillageSimulation::verify()
{
    VillageSimulation sim;
    int mixed = 0;
    for (int frame = 0; frame < 7200; ++frame)
    {
        auto previous = sim.actors();
        sim.update(1.0f / 60);
        int moving = 0;
        for (int i = 0; i < 16; ++i)
        {
            const auto& a = sim.actors()[i];
            float dx = a.position.x - previous[i].position.x, dz = a.position.z - previous[i].position.z;
            float step = hypot(dx,dz);
            if (!isfinite(step) || step > .12f || abs(a.position.x)>29 || abs(a.position.z)>31) return false;
            if (step > .00001f && (sin(a.heading)*dx + cos(a.heading)*dz) / step < .98f) return false;
            if (a.moving) ++moving;
        }
        if (moving == 0) return false;
        if (moving < 16) ++mixed;
    }
    for (const auto& a : sim.actors()) if (a.distance < 100 || a.legs < 5 || a.stops < 1) return false;
    if (mixed < 1000) return false;
    for (int mode = 0; mode < 3; ++mode)
    {
        auto first = camera(mode, 0), last = camera(mode, 8 / .12f);
        if (hypot(first.eye.x-last.eye.x, first.eye.z-last.eye.z) > .001f) return false;
        for (int i=0;i<4000;++i)
        {
            auto c=camera(mode,i/60.0f);
            if (!isfinite(c.eye.x) || !isfinite(c.target.z) || c.eye.y < 2) return false;
            if (mode==1 && abs(c.target.y-c.eye.y) > .2f) return false;
        }
    }
    return true;
}
}
