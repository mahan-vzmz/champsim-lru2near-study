#include "lru2near.h"

#include <cassert>
#include <cstddef>
#include <utility>

lru2near::lru2near(CACHE* cache)
    : lru2near(cache, cache->NUM_SET, cache->NUM_WAY)
{
}

lru2near::lru2near(CACHE* cache, long sets, long ways)
    : replacement(cache),
      NUM_SET(sets),
      NUM_WAY(ways),
      last_used_cycles(static_cast<std::size_t>(sets * ways), 0),
      last_accessed_way(static_cast<std::size_t>(sets), 0)
{
  assert(NUM_SET > 0);
  assert(NUM_WAY > 0);
}

long lru2near::find_victim(uint32_t triggering_cpu, uint64_t instr_id,
                           long set,
                           const champsim::cache_block* current_set,
                           champsim::address ip,
                           champsim::address full_addr,
                           access_type type)
{
  assert(set >= 0);
  assert(set < NUM_SET);

  if (NUM_WAY == 1)
    return 0;

  const std::size_t base =
      static_cast<std::size_t>(set * NUM_WAY);

  long oldest = 0;
  long second_oldest = 1;

  if (last_used_cycles.at(base + 1) <
      last_used_cycles.at(base))
    std::swap(oldest, second_oldest);

  for (long way = 2; way < NUM_WAY; ++way) {
    const uint64_t timestamp =
        last_used_cycles.at(base + static_cast<std::size_t>(way));

    if (timestamp <
        last_used_cycles.at(base +
                            static_cast<std::size_t>(oldest))) {
      second_oldest = oldest;
      oldest = way;
    } else if (timestamp <
               last_used_cycles.at(
                   base +
                   static_cast<std::size_t>(second_oldest))) {
      second_oldest = way;
    }
  }

  const long last_way =
      last_accessed_way.at(static_cast<std::size_t>(set));

  const auto distance_from_last =
      [last_way](long candidate) {
        return candidate >= last_way
                   ? candidate - last_way
                   : last_way - candidate;
      };

  const long oldest_distance =
      distance_from_last(oldest);
  const long second_oldest_distance =
      distance_from_last(second_oldest);

  // In a tie, choose the older candidate.
  return (oldest_distance <= second_oldest_distance)
             ? oldest
             : second_oldest;
}

void lru2near::replacement_cache_fill(
    uint32_t triggering_cpu, long set, long way,
    champsim::address full_addr, champsim::address ip,
    champsim::address victim_addr, access_type type)
{
  assert(set >= 0);
  assert(set < NUM_SET);
  assert(way >= 0);
  assert(way < NUM_WAY);

  const std::size_t index =
      static_cast<std::size_t>(set * NUM_WAY + way);

  last_used_cycles.at(index) = cycle++;
  last_accessed_way.at(static_cast<std::size_t>(set)) = way;
}

void lru2near::update_replacement_state(
    uint32_t triggering_cpu, long set, long way,
    champsim::address full_addr, champsim::address ip,
    champsim::address victim_addr, access_type type,
    uint8_t hit)
{
  assert(set >= 0);
  assert(set < NUM_SET);

  // A miss does not have a valid cache way yet.
  // replacement_cache_fill() handles the later insertion.
  if (!hit)
    return;

  assert(way >= 0);
  assert(way < NUM_WAY);

  // Like the original LRU module, ignore writeback hits.
  if (access_type{type} == access_type::WRITE)
    return;

  const std::size_t index =
      static_cast<std::size_t>(set * NUM_WAY + way);

  last_used_cycles.at(index) = cycle++;
  last_accessed_way.at(static_cast<std::size_t>(set)) = way;
}
