# RV64 `find_victim` test

This directory implements and tests the second part of the project: the
`lru2near` victim-selection algorithm in RISC-V RV64 assembly.

The function follows the assignment ABI:

| Register | Meaning |
| --- | --- |
| `a0` (input) | Address of the first 64-bit timestamp |
| `a1` (input) | Number of ways |
| `a2` (input) | `last_way` |
| `a0` (output) | Selected victim way |

The implementation finds the two oldest ways, chooses the one nearest to
`last_way`, and chooses the older timestamp if the distances are equal. It
uses no stack and no callee-saved registers.

## Build and run on Ubuntu

Run these commands from this directory:

```bash
make clean
make test
```

Expected final line:

```text
7/7 tests passed
```

The generated executable is a statically linked RV64 binary and is executed
through `qemu-riscv64`; it is not linked into the x86-64 ChampSim executable.
The ChampSim policy remains the reference implementation used for the long
trace experiments.
