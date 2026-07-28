# Evaluation Report: LRU vs lru2near in ChampSim

## 1. Objective

This experiment compares the standard `LRU` replacement policy with the custom `lru2near` policy in the Last-Level Cache (LLC). The `lru2near` policy first identifies the two cache blocks with the oldest last-access timestamps as eviction candidates, then evicts the candidate whose `way` index is closest to the most recently accessed `way` in the same set. If both candidates are equidistant, the older one is evicted.

The evaluation was conducted on two SPEC CPU 2017 workloads:

- `605.mcf_s-472B`
- `619.lbm_s-2677B`

## 2. Simulation Setup

| Parameter | Value |
|---|---:|
| Simulator | ChampSim `2026-04` |
| Warmup instructions | 20,000,000 |
| Simulation instructions | 180,000,000 |
| Cores | 1 |
| Baseline policy | `LRU` |
| Custom policy | `lru2near` |

Trace files:

```text
traces/605.mcf_s-472B.champsimtrace.xz
traces/619.lbm_s-2677B.champsimtrace.xz
```

Analyzed output files:

```text
results/mcf_lru.log
results/final_mcf_lru2near.log
results/lbm_lru.log
results/final_lbm_lru2near.log
```

Both final `lru2near` runs completed with `time_exit=0` and `run_rc=0`, confirming that the results are valid and complete.

## 3. Metrics and Formulas

The primary metrics were extracted from ChampSim output:

- `CPU 0 cumulative IPC`
- `LLC ACCESS` count
- `LLC HIT` count
- `LLC MISS` count

LLC Hit Rate:

```text
LLC Hit Rate (%) = (LLC HIT / LLC ACCESS) × 100
```

Misses Per Kilo-Instruction:

```text
LLC MPKI = (LLC MISS / Simulated Instructions) × 1000
```

IPC change relative to LRU:

```text
IPC Change (%) = ((IPC_lru2near − IPC_LRU) / IPC_LRU) × 100
```

## 4. Raw Data

| Workload | Policy | Instructions | Cycles | LLC ACCESS | LLC HIT | LLC MISS |
|---|---|---:|---:|---:|---:|---:|
| `605.mcf` | `LRU` | 180,000,000 | 736,868,581 | 9,796,142 | 851,522 | 8,944,620 |
| `605.mcf` | `lru2near` | 180,000,000 | 737,015,401 | 9,796,203 | 851,873 | 8,944,330 |
| `619.lbm` | `LRU` | 180,000,004 | 405,281,171 | 15,383,144 | 6,809,432 | 8,573,712 |
| `619.lbm` | `lru2near` | 180,000,004 | 405,502,149 | 15,383,231 | 6,809,529 | 8,573,702 |

## 5. Comparison Summary

| Workload | Policy | IPC | LLC MPKI | LLC Hit Rate | IPC Change vs LRU |
|---|---|---:|---:|---:|---:|
| `605.mcf` | `LRU` | 0.2443 | 49.692333 | 8.692422% | — |
| `605.mcf` | `lru2near` | 0.2442 | 49.690722 | 8.695951% | −0.040933% |
| `619.lbm` | `LRU` | 0.4441 | 47.631732 | 44.265542% | — |
| `619.lbm` | `lru2near` | 0.4439 | 47.631677 | 44.265922% | −0.045035% |

## 6. Direct Deltas vs LRU

| Workload | ΔLLC HIT | ΔLLC MISS | ΔLLC MPKI | ΔHit Rate (pp) | ΔIPC |
|---|---:|---:|---:|---:|---:|
| `605.mcf` | +351 | −290 | −0.001611 | +0.003529 | −0.0001 |
| `619.lbm` | +97 | −10 | −0.000056 | +0.000380 | −0.0002 |

Negative values in the ΔLLC MISS and ΔMPKI columns indicate a reduction in misses, i.e. a marginal improvement on that metric.

## 7. Analysis

### 7.1. Workload `605.mcf`

`mcf` is highly memory-intensive. Under both policies the LLC miss rate is approximately 91.3% and IPC remains near 0.244.

Compared to LRU, `lru2near` reduced misses by 290 and produced 351 additional hits. This translates to an LLC hit-rate increase of roughly 0.003529 percentage points and an MPKI decrease of about 0.001611. Despite this marginal LLC improvement, the printed IPC dropped from 0.2443 to 0.2442.

Therefore, on `mcf`, the proximity-to-last-way criterion was able to eliminate only a very small number of misses, and this change was insufficient to produce a measurable improvement in processor throughput.

### 7.2. Workload `619.lbm`

`lbm` has a noticeably higher LLC hit rate of approximately 44.27%. However, the difference between the two policies remains very small on this workload as well.

`lru2near` recorded only 10 fewer misses and 97 more hits than LRU. MPKI decreased by roughly 0.000056 and the hit rate increased by just 0.000380 percentage points. At the same time, the printed IPC dropped from 0.4441 to 0.4439.

Consequently, the new policy shows no practical advantage over LRU on `lbm` either.

### 7.3. IPC Precision Considerations

ChampSim prints cumulative IPC with four decimal places in these outputs. Because the difference between the two policies is very small and close to the display precision, the reported IPC-change percentages should be considered approximate.

If IPC is computed directly from the `Instructions / Cycles` ratio at higher precision, the IPC change for `mcf` is approximately `−0.019921%` and for `lbm` approximately `−0.054495%`. Both methods lead to the same conclusion: the IPC change is negative and its magnitude is less than 0.06%.

## 8. Conclusion

The results show that `lru2near` slightly reduced LLC misses and marginally increased the hit rate in both workloads, but this did not translate into higher IPC.

- On `mcf`, misses decreased by 290, yet printed IPC dropped by about 0.041%.
- On `lbm`, only 10 fewer misses were observed and printed IPC dropped by about 0.045%.
- The largest hit-rate change was just 0.003529 percentage points.
- IPC differences in both workloads are below 0.06%.

Under this configuration and for these two traces, the `lru2near` policy does not provide a meaningful performance advantage over standard LRU. This result suggests that way-index proximity to the last access is not, on its own, a strong predictor of future block reuse. Nevertheless, the new policy was correctly implemented and operated without errors or instability, successfully exercising an alternative replacement behavior within ChampSim.

## 9. Reproducing the Counter Extraction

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
