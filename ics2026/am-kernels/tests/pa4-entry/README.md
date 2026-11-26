# ucontext initial stack regression (RV32 NEMU)

`entry.S` uses its initial `sp` directly, reserves 64 bytes, writes canaries,
yields, and checks every word. Two address spaces map the same code and stack
virtual addresses to different physical pages and alternate 128 times each.
There is no Nanos-lite, PCB, loader, Navy `_start`, or user-side SP initializer.
The test caller still allocates/maps the user stack, as required by PA2026.

Modes (`mainargs=`):

- `s`: CTE then VME, untouched `ucontext` SP.
- `v`: VME then CTE, untouched `ucontext` SP.
- `e`: explicitly override Context SP to 128 bytes below the user area end.
- `t`: untouched SP, enable interrupts inside the first yield handler of each
  address space and require timer reentry on the current kernel stack.

Before the fix, `ucontext` reused `kcontext`'s kernel-stack SP. In mode `s`, the
first trap frame overwrote the user's canary (`1234abcd` became `0`) and NEMU
reported BAD TRAP. Assigning an independent user SP in the control case passed.
The production fix initializes SP at the top of the user area; it does not
allocate stack pages or replace the caller's argument/startup layout.

Build with the same RV32 flags used by the rest of this project. The shared
`../pa4-api/run.py` includes all four modes and requires a GOOD TRAP plus the
`PA4_ENTRY_PASS` marker. Run it with `--out` to preserve earlier evidence.

This is an independent regression, not the official hidden Simple VME test.
