#include "Simulation.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace Lifecycle
{
Simulation::Simulation(Mode mode, size_t capacity, size_t initial) : m_mode(mode), m_slots(capacity)
{
    if (capacity == 0 || initial > capacity) throw std::invalid_argument("Invalid capacity/initial count.");
    if (mode == Mode::pool) m_pool.resize(capacity);
    m_free.reserve(capacity);
    m_pending_delete.reserve(capacity);
    m_snapshot.reserve(capacity);
    for (size_t index = capacity; index > 0; --index) m_free.push_back(index - 1);
    for (size_t index = 0; index < initial; ++index) create();
}

Simulation::Entity& Simulation::entity(size_t index)
{
    return m_mode == Mode::pool ? m_pool[index] : *m_slots[index].heap;
}
const Simulation::Entity& Simulation::entity(size_t index) const
{
    return m_mode == Mode::pool ? m_pool[index] : *m_slots[index].heap;
}
const Simulation::Entity* Simulation::resolve(Handle handle) const
{
    if (handle.slot >= m_slots.size()) return nullptr;
    const auto& slot = m_slots[handle.slot];
    return slot.alive && slot.generation == handle.generation ? &entity(handle.slot) : nullptr;
}
void Simulation::create()
{
    if (m_free.empty()) throw std::logic_error("No reusable slot at commit.");
    const size_t index = m_free.back();
    m_free.pop_back();
    auto& slot = m_slots[index];
    if (m_mode != Mode::pool)
    {
        slot.heap = std::make_unique<Entity>();
        ++m_counters.allocations;
    }
    auto& value = entity(index);
    value = Entity{}; // A reused object must reset its complete state.
    value.id = m_next_id++;
    value.x = static_cast<uint32_t>((value.id * 17) % 1000);
    value.y = static_cast<uint32_t>((value.id * 31) % 1000);
    value.payload.fill(value.id);
    slot.alive = true;
    ++m_counters.active;
    ++m_counters.stored;
    m_counters.peak_stored = std::max(m_counters.peak_stored, m_counters.stored);
}
void Simulation::release(size_t index)
{
    if (m_mode != Mode::pool)
    {
        m_slots[index].heap.reset();
        ++m_counters.frees;
    }
    --m_counters.stored;
    m_free.push_back(index);
}
bool Simulation::destroy(Handle handle)
{
    if (!resolve(handle)) { ++m_counters.rejected_destroys; return false; }
    auto& slot = m_slots[handle.slot];
    if (slot.generation == std::numeric_limits<uint64_t>::max()) throw std::overflow_error("Handle generation exhausted.");
    slot.alive = false; // Logical death is immediate in all modes.
    ++slot.generation;
    --m_counters.active;
    if (m_mode == Mode::immediate) release(handle.slot);
    else m_pending_delete.push_back(handle.slot);
    return true;
}
bool Simulation::spawn()
{
    if (m_counters.active + m_pending_spawn == m_slots.size())
    {
        ++m_counters.rejected_spawns;
        return false;
    }
    if (m_mode == Mode::immediate) create();
    else ++m_pending_spawn;
    return true;
}
void Simulation::begin_frame()
{
    if (!m_pending_delete.empty() || m_pending_spawn != 0) throw std::logic_error("Commit before the next frame.");
    m_snapshot.clear();
    for (size_t index = 0; index < m_slots.size(); ++index)
        if (m_slots[index].alive) m_snapshot.push_back({index, m_slots[index].generation});
}
void Simulation::update_snapshot()
{
    for (const auto handle : m_snapshot)
    {
        if (!resolve(handle)) continue;
        auto& value = entity(handle.slot);
        ++value.ticks;
        value.x = (value.x + 7) % 1000;
        value.y = (value.y + 3) % 1000;
        value.payload[0] += value.x;
    }
}
void Simulation::commit()
{
    for (const size_t index : m_pending_delete) release(index);
    m_pending_delete.clear();
    for (size_t index = 0; index < m_pending_spawn; ++index) create();
    m_pending_spawn = 0;
}
size_t Simulation::reserved_bytes() const
{
    return m_slots.capacity() * sizeof(Slot) + m_pool.capacity() * sizeof(Entity) +
        (m_free.capacity() + m_pending_delete.capacity()) * sizeof(size_t) + m_snapshot.capacity() * sizeof(Handle);
}
uint64_t Simulation::checksum() const
{
    // Commutative across slot ordering; integer overflow is defined for uint64_t.
    uint64_t result = 0;
    for (size_t index = 0; index < m_slots.size(); ++index)
    {
        if (!m_slots[index].alive) continue;
        const auto& value = entity(index);
        uint64_t hash = value.id * 1099511628211ULL + value.ticks;
        hash = (hash ^ value.x) * 1099511628211ULL + value.y;
        for (const auto field : value.payload) hash = (hash ^ field) * 1099511628211ULL;
        result += hash;
    }
    return result;
}
const char* Simulation::name(Mode mode)
{
    switch (mode)
    {
    case Mode::immediate: return "immediate";
    case Mode::deferred: return "deferred";
    case Mode::pool: return "pool";
    }
    return "unknown";
}
}
