#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace Lifecycle
{
// This experiment owns all entities. Clients retain handles, not borrowed pointers.
class Simulation final
{
public:
    enum class Mode { immediate, deferred, pool };
    struct Handle { size_t slot; uint64_t generation; };
    struct Entity
    {
        uint64_t id = 0, ticks = 0;
        uint32_t x = 0, y = 0;
        std::array<uint64_t, 13> payload{};
    };
    struct Counters
    {
        uint64_t allocations = 0, frees = 0, rejected_spawns = 0, rejected_destroys = 0;
        size_t active = 0, stored = 0, peak_stored = 0;
    };
    Simulation(Mode mode, size_t capacity, size_t initial);
    void begin_frame();
    bool destroy(Handle handle);
    bool spawn();
    void update_snapshot();
    void commit();
    const Entity* resolve(Handle handle) const;
    Handle handle_at(size_t index) const { return {index, m_slots.at(index).generation}; }
    const std::vector<Handle>& snapshot() const { return m_snapshot; }
    const Counters& counters() const { return m_counters; }
    size_t pending_deletes() const { return m_pending_delete.size(); }
    size_t pending_spawns() const { return m_pending_spawn; }
    size_t reserved_bytes() const;
    uint64_t checksum() const;
    static const char* name(Mode mode);
private:
    struct Slot
    {
        std::unique_ptr<Entity> heap;
        uint64_t generation = 1;
        bool alive = false;
    };
    Entity& entity(size_t index);
    const Entity& entity(size_t index) const;
    void create();
    void release(size_t index);
    Mode m_mode;
    std::vector<Slot> m_slots;
    std::vector<Entity> m_pool;
    std::vector<size_t> m_free, m_pending_delete;
    std::vector<Handle> m_snapshot;
    size_t m_pending_spawn = 0;
    uint64_t m_next_id = 1;
    Counters m_counters;
};
static_assert(sizeof(Simulation::Entity) == 128);
}
