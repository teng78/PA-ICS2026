# Sv32 first-level leaf regression

This guest constructs page tables directly, independent of AM map/vme_init.
Sv32 R/X bits distinguish a leaf PTE from a pointer to a lower-level table.
A first-level leaf maps 4 MiB; its low PPN bits come from VPN[0]. This is the
base Sv32 page-walk encoding, not a TLB, page allocator, or permission feature.
The AM and Nanos-lite allocators continue to allocate ordinary 4 KiB pages.

The test runs on the actual RV32 NEMU. Two roots map the same virtual range to
different physical 4 MiB regions, with ordinary 4 KiB pages immediately after
them. It checks reads, writes, virtual instruction fetch, 4 KiB/4 MiB boundaries,
and 128 yields with alternating address spaces. `mainargs=b` intentionally
misaligns a first-level leaf and must stop with the corresponding NEMU assertion.

Before the fix, activating a valid root treated the 4 MiB kernel leaf as a page
table, interpreted instruction bytes as PTEs, and accessed PA 0x000012e4 at
PC 0x800002e4. The same test passes after recognizing first-level leaf entries.

Reference: RISC-V Privileged Architecture, Sv32 address translation process:
https://docs.riscv.org/reference/isa/priv/supervisor.html

Run using `../pa4-api/run.py`; this is an independent regression, not the
unavailable official hidden test. Invalid mappings use the PA's assertion
model, without adding recoverable page faults or privilege enforcement.
