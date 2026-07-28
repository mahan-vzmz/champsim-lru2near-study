# ChampSim Cache Replacement Study

> Custom LLC replacement policy that selects eviction victims based on **proximity to the last accessed way**, implemented in both C++ (ChampSim module) and RISC‑V RV64 assembly.

[![Language: C++](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](replacement/lru2near/)
[![Language: RISC‑V ASM](https://img.shields.io/badge/RISC--V-RV64-orange.svg)](rv64_find_victim/)
[![Tests: 7/7](https://img.shields.io/badge/RV64_tests-7%2F7_passed-brightgreen.svg)](rv64_find_victim/)
[![Simulator: ChampSim](https://img.shields.io/badge/ChampSim-2026--04-purple.svg)](https://github.com/ChampSim/ChampSim)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

---

## Algorithm

Standard LRU always evicts the **single oldest** cache block. The custom `lru2near` policy refines this by considering **spatial proximity**:

```mermaid
flowchart TD
    A["Scan all ways in the set"] --> B["Find the 2 ways with the<br/>oldest timestamps"]
    B --> C["Compute distance of each<br/>candidate from last_way"]
    C --> D{"Which candidate<br/>is closer?"}
    D -- "Candidate A is closer" --> E["Evict A"]
    D -- "Candidate B is closer" --> F["Evict B"]
    D -- "Equal distance" --> G["Evict the older one<br/>(tie‑break)"]
```

> The policy is named `lru2near` throughout this repository.  
> The assignment PDF also refers to it as `near2lru`; both names describe the same policy.

---

## Repository Layout

```text
replacement/lru2near/
├── lru2near.h              C++ header — class declaration
└── lru2near.cc             C++ source — find_victim / fill / update

rv64_find_victim/
├── find_victim.S           RISC‑V RV64 assembly implementation
├── test_find_victim.c      C test harness (7 test cases)
├── Makefile                Cross‑compile & QEMU runner
└── README.md               ABI reference & build instructions

lru2near_config.json        ChampSim config for the custom policy
lru_config.json             ChampSim config for baseline LRU
ChampSim_LRU_vs_lru2near_Report.md
                            Detailed experiment report (Persian)
```

---

## Experiment Results

Both policies were benchmarked under identical conditions on two SPEC CPU 2017 traces:

| Parameter | Value |
|---|---:|
| Simulator | ChampSim `2026‑04` |
| Warmup | 20 M instructions |
| Simulation | 180 M instructions |
| Cores | 1 |

### Performance Comparison

| Workload | Policy | IPC | LLC MPKI | LLC Hit Rate |
|---|---|---:|---:|---:|
| `605.mcf_s` | LRU | 0.2443 | 49.6923 | 8.69% |
| `605.mcf_s` | **lru2near** | 0.2442 | 49.6907 | 8.70% |
| `619.lbm_s` | LRU | 0.4441 | 47.6317 | 44.27% |
| `619.lbm_s` | **lru2near** | 0.4439 | 47.6317 | 44.27% |

**Key findings:**
- `lru2near` reduced LLC misses slightly in both workloads (−290 for mcf, −10 for lbm)
- IPC differences are below 0.06% — within ChampSim's display precision
- Way‑proximity alone is not a strong predictor of future block reuse for these traces

See the [full experiment report](ChampSim_LRU_vs_lru2near_Report.md) for raw counters, formulas, and workload‑by‑workload analysis.

---

## RV64 Assembly Test

The `find_victim` algorithm is independently implemented in RISC‑V RV64 assembly as a pure **leaf function** (no stack, caller‑saved registers only).

**Function ABI:**

| Register | Direction | Meaning |
|---|---|---|
| `a0` | input | Address of the 64‑bit timestamp array |
| `a1` | input | Number of ways |
| `a2` | input | `last_way` index |
| `a0` | output | Selected victim way |

**Running the tests** (requires `riscv64-linux-gnu-gcc` and `qemu-riscv64`):

```bash
cd rv64_find_victim
make clean && make test
```

```text
[PASS] PDF example: nearest of ways 1 and 6
[PASS] oldest wins when it is closer
[PASS] older candidate wins an equal-distance tie
[PASS] scan keeps the two smallest timestamps
[PASS] two-way set
[PASS] one-way defensive case
[PASS] zero-way defensive case

7/7 tests passed
```

---

## Technologies

| Area | Tool |
|---|---|
| Simulator | [ChampSim](https://github.com/ChampSim/ChampSim) `2026‑04` |
| Policy code | C++17 |
| Assembly | RISC‑V RV64GC |
| Cross‑compilation | `riscv64-linux-gnu-gcc` |
| Emulation | QEMU user‑mode (`qemu-riscv64`) |
| Benchmarks | SPEC CPU 2017 (`605.mcf_s`, `619.lbm_s`) |

---

## License

This project is licensed under the [MIT License](LICENSE).
