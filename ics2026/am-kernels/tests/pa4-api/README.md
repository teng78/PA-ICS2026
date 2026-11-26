# RV32 PA4 regression tests

These tests execute guest RISC-V32 instructions in the project's NEMU. They are
local regressions, not the official OJ's hidden Simple VME test.

From the full ICS2026 project root in the configured WSL environment:

```sh
source ~/.config/ics2026/env.sh
make -C nemu -j8
python3 am-kernels/tests/pa4-api/run.py
```

The runner requires the final RV32 configuration with DiffTest disabled. It
builds each AM/Nanos-lite image, uses SDL's dummy drivers, checks real exit
statuses and assertion markers, and writes command lines, image hashes, logs,
and `oj-regression-summary.json` to `../ics2026-validation`. An alternative
output directory can be supplied with `--out`. It does not contact the OJ.
The last case leaves the Nanos-lite image built for the four-process demo.

## Independent AM cases

`pa4-api` accepts `mainargs=c` (CTE then VME) or `mainargs=v` (VME then CTE).
The CTE-first case also tests yield with paging off. Both test dirty page
allocations, same-VA/different-PA user contexts, remapping, kernel/user context
switches, NULL pdir borrowing, all writable GPRs, 16-byte stack alignment,
Context initialization, nested yield, and iset/ienabled against mstatus.MIE.
Each user yields at least 64 times and reenters CTE at least 16 times.
The assembly payload initializes its own virtual stack; it does not use
Nanos-lite, a PCB, a loader, or Navy's CRT.

`../pa4-entry` closes a gap in that test: its user entry uses the initial SP
from ucontext directly, with no startup initialization. The four modes cover
both initialization orders, an explicit caller SP override, and timer reentry
inside a yield handler. Each context checks its stack canaries across 128
yields. See that test's README for the reproduced failure before the fix.

`mainargs=d/l/u` intentionally accesses a cleared directory entry, a cleared
leaf valid bit, or an unmapped address. The required result is NEMU's invalid
Sv32 assertion, not GOOD TRAP or a recoverable guest page fault. These negative
cases are successful only if the expected assertion is observed.

The course model ignores map's prot argument. prot=0 is also used by the
framework's kernel identity mappings. The tests distinguish this from an
invalid hardware PTE. unprotect remains a no-op under the course's no-reclaim
model; no claim of general address-space destruction is made.

`../pa4-vme-dirty` reproduces the page-table initialization defect by returning
pages filled with 0xa5. `../pa4-vme-isa` tests FENCE, FENCE.I, SFENCE.VMA and CSR
variants separately, then constructs two Sv32 address spaces without AM's
map/vme_init and performs 128 yields, remapping, boundary accesses, and virtual
instruction fetches. No host C memory simulation substitutes for execution.

## Other cases and limitations

The runner also exercises the existing context, VME, timer, user/reentry,
dummy, file, C++, runtime/exec, brk, yield-os, and demo boot tests. Finite cases
require GOOD TRAP and a zero exit status. exec-test is stopped at counter 20;
yield-os and demo boot are bounded observations, not natural exits.

Interactive GUI, NTerm/BusyBox, and Spike differential tests are recorded
separately in the accompanying validation evidence. Passing these local cases
does not establish that an unavailable hidden OJ test passes.
