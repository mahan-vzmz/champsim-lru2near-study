#ifndef REPLACEMENT_LRU2NEAR_H
#define REPLACEMENT_LRU2NEAR_H

#include <vector>

#include "cache.h"
#include "modules.h"

/**
 * lru2near — Proximity-aware LRU cache replacement policy.
 *
 * Unlike standard LRU (which always evicts the single oldest block),
 * lru2near selects the victim from the two oldest cache ways based on
 * spatial proximity to the most recently accessed way in the same set:
 *
 *   1. Find the two ways with the smallest (oldest) timestamps.
 *   2. Compute the absolute distance of each candidate from last_way.
 *   3. Evict the candidate that is closer to last_way.
 *   4. Break ties in favor of the older candidate.
 *
 * This policy is designed as a drop-in ChampSim replacement module
 * compatible with the 2026-04 module interface.
 */
class lru2near : public champsim::modules::replacement
{
  long NUM_SET;
  long NUM_WAY;

  std::vector<uint64_t> last_used_cycles;
  std::vector<long> last_accessed_way;

  uint64_t cycle = 1;

public:
  explicit lru2near(CACHE* cache);
  lru2near(CACHE* cache, long sets, long ways);

  long find_victim(uint32_t triggering_cpu, uint64_t instr_id, long set,
                   const champsim::cache_block* current_set,
                   champsim::address ip, champsim::address full_addr,
                   access_type type);

  void replacement_cache_fill(uint32_t triggering_cpu, long set, long way,
                              champsim::address full_addr,
                              champsim::address ip,
                              champsim::address victim_addr,
                              access_type type);

  void update_replacement_state(uint32_t triggering_cpu, long set, long way,
                                champsim::address full_addr,
                                champsim::address ip,
                                champsim::address victim_addr,
                                access_type type, uint8_t hit);
};

#endif
