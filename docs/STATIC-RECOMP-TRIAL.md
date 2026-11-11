# Static recompilation trial

User authorized the bounded practical trial on 2026-11-11. Active branch:
`codex/static-recomp-trial`. This is an isolated investigation, not an engine
switch or installed gameplay update. Normal Tanktics remains SHA256
`C4E001194D33A8F9627A44A3D6B386B656332F38A9D1C94AC2BC695879730313`.
The unfinished patrol candidate is privately preserved at `10c5266c` on
`codex/playable-integration`.

## Delivery candidate and decision gate

First execute original pathfinding ground-grid construction at `0x4a26b0`
with genuine authored level inputs, compare its output with the existing
reconstruction, then expand to a complete original route query if dependencies
remain bounded. The eventual normal-play benchmark is a scripted patrol in an
actual Stone Age level using the original route decisions through the existing
host. Isolated generated code does not satisfy that integration benchmark.

Measure host/tool support, indirect calls, original memory ownership, precision,
API/bridge requirements and validation cost. A menu boot or instruction count
does not demonstrate savings. Keep one authoritative state for any integrated
simulation slice. Do not replace unknown calls with successful fake callbacks.

## Actual findings so far

- Original PE SHA256:
  `efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10`.
- No installed WSL/Linux environment. Existing LLVM-MinGW can build Windows tools.
- SR checkout `ac690ddf3010bc3d2c875cb1b5e8da4f53a8d5b3`: SRW x64-output
  tool built from 21 objects using its bundled disassembler. Static linking
  removes its missing C++ runtime DLL dependency. Tanktics has 85 PE sections,
  exceeding SRW's default 32; increasing that tool limit to 128 admits the image
  (87 sections after its own import/data splits). It then correctly requires
  external `relocations.csv`, because original relocations are stripped.
  No address-reference list was fabricated. SRW has not generated working code.
- SwARc checkout `6399a549b5108983970d937dd90aa4e303b07e08`;
  Zydis `a2278f1d254e492f6a6b39f6cb5d1f5d515659dc`, Zycore
  `0b2432ced0884fd152b471d97ecf0258ff4d859f`.
  Offline lifter built on Windows from 40 objects. The authored Windows arena
  supplies actual reserved/committed memory for this offline tool only. It does
  not implement the game runtime, signals or write watching.
- SwARc originally recognized only `.text`. Tanktics has 33 executable sections,
  including `CROUTON_`, `COBJMOVE` and `TANK_COD`. An exact executable-section
  range patch admits those sections without classifying intervening data as code.
  The initial one-instruction undecodable trap was rejected as a failed result.
- Patched lifter translates `0x4a26b0`, `0x4ae000`, `0x4ae100`: three functions,
  165 instructions, no reported unsupported sites or warnings. The generated
  C++ also compiles successfully with existing LLVM-MinGW. It has no x87 or
  indirect-call dispatch operations; one recovered jump table is emitted as a
  checked switch. Therefore this slice says nothing about x87 fidelity yet.
- Function-entry metadata comes from retained `functions.csv` (2,906 entries).
  Body extents, noreturn facts and Ghidra jump-table exports were not supplied by
  that conversion; empty metadata files are explicitly incomplete, not evidence
  that the whole game lacks those features. No manifest overrides were used.

## Remaining work

No generated routine has executed yet. The compiled slice needs actual guest
map dimensions (`0x66ae88` pointer), 16-byte source cells (`0x5c9000`), original
material permissions (`0x68b0a0`) and original image/jump-table data. Output is
the original 128-stride grid at `0x5b0ef8`. Supply these through recovered source
formats, not assumed layouts or a competing terrain implementation. Check stack
return, memory boundaries and output against real levels before widening.

The only unresolved symbols in this generated object are the actual guest base
and a fatal bad-jump handler. A handler must stop with diagnostic evidence; it
must never turn an unresolved transfer into successful gameplay.

Retained generated code, commercial inputs, logs and dependency trees stay in
ignored `world-research/static-recomp-trial` and
`native-prototype/deps/static-recomp-trial`. Only authored trial sources and
this report belong in private source control.

## Rebuilding the offline tool

With the pinned dependency checkouts already present in the main workspace:

```powershell
node scripts/recomp-trial-build.cjs ../..
```

Run from the trial worktree; the argument points to the main workspace containing
the existing ignored LLVM/dependency directory. This builds only the offline
lifter, not a playable Windows runtime or an installed Tanktics executable.
