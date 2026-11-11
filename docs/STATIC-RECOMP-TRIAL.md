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

## Grid execution result (2026-11-11)

The original grid builder and permission initializer now execute: four functions,214 instructions. Existing normal-host contact caches supplied explicit shape/material fields for Stone Ages1-4,Training1,Medieval1,Industrial1,Future1. These are reconstructed startup inputs from real authored levels,not original-runtime memory captures. Original resource6:0 TRACKINFO bytes are retained byte-for-byte in the driving cache and copied to their source runtime table at0x559728;original4a5010 computes its permissions itself. The initial all-blocked output came from omitting this loaded table,not a demonstrated gameplay discrepancy.

Eight ACTUAL runs exit0:113512 terrain cells match the current terrain-only permission construction,zero out-of-domain writes,and original stack/callee-saved register checks pass. Liquid,scenery,actor/reservation overlays and whole route decisions are NOT covered. Fatal bad-jump handling never executed in these runs.

## Remaining work

 The executed slice uses guest
map dimensions (`0x66ae88` pointer), 16-byte source cells (`0x5c9000`), original
material permissions (`0x68b0a0`) and original image/jump-table data. Output is
the original 128-stride grid at `0x5b0ef8`. The authored grid-input bridge supplies only fields read by these routines.
Do not extrapolate its zero-filled unused fields into complete native actor or terrain construction.

The grid generated object requires only the actual guest base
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

## Route dependency assessment

Actual lift of original wrapper4a3a70 emits168functions/7505instructions with no reported unsupported sites,but122 indirect dispatch sites and204 x87 helper operations. This is a static reachable graph,not proof each dependency executes for a route.

The coherent flood/trace/endpoint kernel (4a3dc0,4a44b0,4a4ae0,4a4c90,4a3c30,4a3ba0) lifts16functions/1254instructions,no indirect dispatch sites,204 x87 operations. Next bounded step is preserve exact x87 arithmetic using the tool's pinned SoftFloat implementation,then execute this kernel with genuine grid/descriptor inputs and original RNG state. Do not substitute host-double stubs. Neither route variant has compiled/executed yet. Compare the cost of the original actor-wrapper bridge after the kernel works;do not silently turn this into a full Windows runtime port.

## Route execution checkpoint (2026-11-11)

Built pinned SoftFloat3e (302 objects,8086 NaN specialization,thread-local state) and SwARc x87 model on Windows using upstream source/configuration lists. The initial archive invocation exceeded the Windows command-line limit; a response file fixed linking without recompiling completed objects. Strict floating-point options remain enabled.

Upstream hardware oracle ran2,756,400cases:1,345failures,all in fsin/fsincos/fptan/fpatan/fyl2x/fyl2xp1 categories;unmasked-exception checks0failures. Every exact-operation category used by this route slice passes. This does NOT qualify the entire x87 model or whole-game math. Transcendental discrepancies remain an explicit concern before broader adoption.

With original4a50b0 direction-table initialization included,the kernel translates17functions with no reported unsupported sites/warnings. Generated code and route runner compile. A real ordinary-host fixture exports29 starting-patrol requests across StoneAge1-6 after4ordinary startup frames,including complete actor occupancy,admitted cells,descriptor endpoints and actual source RNG seed. The first1-frame export failed because script packets were not consumed yet;the corrected export succeeds. Reference solver uses a local RNG copy and does not mutate the world.

All29 ACTUAL translated-kernel runs exit0: availability,path node count/every node,adjusted endpoints and final RNG state match the current recovered solver. Queue/path buffer guards and ABI checks pass. SoftFloat-only paths are forced,with persistent original FPU context across calls. Both original RNG and flood/trace arithmetic execute from generated code;there are no success callbacks or original-call stubs.

The query boundary currently supplies admitted cells from existing original actor-aware policy;it does NOT execute the full original actor wrapper4a3a70. This is a coherent solver-kernel interface,not proof of complete original actor-memory or Windows runtime integration. Next trial step: connect the same reusable generated kernel to the ordinary SourceNativePathDescriptors query hook in the isolated build,then validate actual patrol motion and shared affected behavior. Normal installed Tanktics remains unchanged.

## Bounded static-recompilation trial completed (2026-11-11)

The isolated codex/static-recomp-trial build now calls a generated original route kernel through the ordinary SourceNativePathDescriptors query hook. The host retains authoritative occupancy, admission policy, descriptor lifecycle and world RNG. A single persistent guest arena executes original endpoint relocation, flood, tracing and RNG routines; failures stop with diagnostics rather than falling back. Installed normal copy remains **C4E00119**; the trial is not installed, accepted or merged to main.

**Evidence:** previous standalone execution matched all 29 genuine Stone Age 1–6 patrol requests (every node, endpoints, availability and final RNG); eight terrain datasets matched 113,512 cells. The connected candidate passed the actual starting-patrol gate: all 29 patrols moved and **104 recompiled queries** supplied ordinary movement. Actual Future 1 shared startup/outcome and native water/input gates exited 0. These are normal-host connections exercised by automated level tests, not a manual user playtest or installed feature.

**Broader validation limits:** command-queue factory-rim movement fails at the same fractional endpoint in both this hybrid and the preserved manual patrol candidate. This pre-existing uninstalled patrol integration regression blocks combined promotion; it is not a generated-kernel discrepancy. Training 4 acid-redirection fails its retained baseline case. Additional boat and cannon runs emitted failure diagnostics (staged lethal transition; unresolved native projectile target/retirement). Their terminal exit status was lost when tool output exceeded context; do not count them as passed or attribute them to the recompiler without paired comparison. Frontend/world-self logs reach expected final checks with empty stderr, but terminal status was also not retained; these are not newly certified gates. No test process remains running.

**Decision:** selective static recompilation is technically feasible without replacing the whole engine. This already-reconstructed solver shows exact agreement, so replacing it demonstrates neither an accuracy gain nor a net completion-time saving. Preserve this narrow bridge as an optional reference/integration tool for difficult original routines; do not adopt a wholesale engine switch or expand into the 168-function actor wrapper by default. Next normal-playable work should resolve the preserved patrol integration regression before promotion. Choose another recompiled slice only where it replaces a demonstrated costly missing dependency. No CPU-performance speedup or supported full-port time estimate follows from this trial.

Broader x87 support is not fully qualified: hardware oracle has 1,345 transcendental discrepancies among 2,756,400 cases; exact-operation categories used by this kernel pass. Full actor-memory, indirect dispatch, Windows runtime/media, collision and physics integration are outside this executed slice. SRW remains blocked on stripped relocation metadata. Commercial generated code, original inputs, dependencies, binaries and logs remain ignored; only authored sources/report are preserved privately.

Authored route-api.h and route-kernel.cpp are allowlisted; repository review: 275 proposed, zero excluded/unexpected/missing. The bridge compile/link and successful gates above precede this documentation closeout. See trial report for evidence and rebuild boundaries. Backlog remains unchanged; no ticket fix or user acceptance is inferred.


### Connected build boundary

Compile ordinary world-preview.cpp with TANKTICS_WORLD_LIBRARY and TANKTICS_RECOMP_ROUTE_TRIAL. Link current normal frontend object plus authored route-kernel.cpp, guest-memory-windows.cpp, pinned SwARc PeImage.cpp, generated lift-route-kernel output, pinned x87 object and SoftFloat archive, with existing SDL/Media Foundation libraries. Retain generated headers/assets from the established normal baseline. Isolated executable: native-prototype/bin/tanktics-recomp-connected.exe in the main workspace, using existing bin runtime dependencies and game/tanktics.exe. It is not the Tanktics shortcut target. Do not substitute older 16-function output: the executed kernel includes original 4a50b0 initialization.

Evidence under world-research/static-recomp-trial: connected-patrol, connected-future1, connected-water, connected-commands, manual-patrol-commands, connected-training4, connected-boats and connected-cannon stdout/stderr. Earlier grid and 29-request route-matrix runs remain there. No commercial generated code or dependencies are committed.
