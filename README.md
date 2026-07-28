# ChampSim Cache Replacement Study

This repository contains a reproducible cache-replacement study for ChampSim.
It compares the standard `LRU` policy with a custom `lru2near` policy and
includes an independent RISC-V RV64 implementation of the assignment's
`find_victim` algorithm.

## Project goals

The custom policy follows this rule:

1. Find the two ways with the oldest timestamps.
2. Measure each candidate's distance from `last_way`.
3. Evict the candidate whose way index is closer to `last_way`.
4. If the distances are equal, evict the older candidate.

The policy name is written as `lru2near` throughout this repository. The
assignment PDF also uses the name `near2lru` in some places; both names refer to
the same policy.

## Repository layout

```text
replacement/lru2near/       ChampSim replacement-policy implementation
lru2near_config.json         ChampSim configuration for the custom policy
lru_config.json              ChampSim configuration for baseline LRU
rv64_find_victim/            Standalone RV64 assembly implementation and tests
ChampSim_LRU_vs_lru2near_Report.md
                            Detailed experiment report (Persian)
```

The RV64 program is intentionally standalone. It validates the required
assembly function through `qemu-riscv64`; it is not linked into the x86-64
ChampSim executable. The long-trace experiments use the ChampSim policy under
`replacement/lru2near/`.

## ChampSim experiments

Both policies were run with the same settings:

| Parameter | Value |
| --- | ---: |
| Warmup instructions | 20,000,000 |
| Simulation instructions | 180,000,000 |
| Cores | 1 |
| Workloads | `605.mcf_s-472B`, `619.lbm_s-2677B` |

Final measurements:

| Workload | Policy | IPC | LLC MPKI | LLC hit rate |
| --- | --- | ---: | ---: | ---: |
| `605.mcf` | LRU | 0.2443 | 49.692333 | 8.692422% |
| `605.mcf` | lru2near | 0.2442 | 49.690722 | 8.695951% |
| `619.lbm` | LRU | 0.4441 | 47.631732 | 44.265542% |
| `619.lbm` | lru2near | 0.4439 | 47.631677 | 44.265922% |

The custom policy reduced LLC misses slightly in both workloads, but did not
improve IPC for these traces. The differences are very small, so the report
also discusses the precision of ChampSim's printed IPC values.

See [`ChampSim_LRU_vs_lru2near_Report.md`](ChampSim_LRU_vs_lru2near_Report.md)
for raw counters, formulas, calculations, and workload-by-workload analysis.

## RV64 assembly test

Requirements on Ubuntu:

- `riscv64-linux-gnu-gcc`
- `qemu-riscv64`

Run:

```bash
cd rv64_find_victim
make clean
make test
```

Expected result:

```text
7/7 tests passed
```

The function ABI is:

| Register | Meaning |
| --- | --- |
| `a0` input | Address of the first 64-bit timestamp |
| `a1` input | Number of ways |
| `a2` input | `last_way` |
| `a0` output | Selected victim way |

The test suite covers the PDF example, oldest-candidate selection, equal
distance tie-breaking, two-way sets, and defensive one-way/zero-way inputs.

## Reproducing the counter summary

After running ChampSim and storing its output under `results/`, extract the
relevant counters with:

```bash
for f in \
  results/mcf_lru.log \
  results/final_mcf_lru2near.log \
  results/lbm_lru.log \
  results/final_lbm_lru2near.log
do
  echo
  echo "===== $f ====="
  grep 'CPU 0 cumulative IPC' "$f" | tail -n 1
  grep 'LLC TOTAL' "$f" | tail -n 1
done
```

Trace files are not included in this repository because they are large
generated inputs. Build products, logs, and local result files should remain
untracked.

## License

MIT
