# Progress report — 2026-10-15

**Sound Options milestone:** original28:11 artwork decoded and navigable; both controls reproduce recovered geometry/formulas, FX gain is live, return preserves main-menu state, and settings save only to the native prototype. 16 new screen checks plus all supported existing regression suites pass. Initial Sound Options capture matches307,200 original-source pixels; main-menu regression captures remain unchanged. Backup114 files preserved. Music/CD audio, original help font and fades remain incomplete. Detailed evidence, limitations and manual tests are in `sound-options-findings.md`.

**Audio milestone complete:** original events 0/1/3 mapped to front-end bank 26:5/27:5 and integrated with SDL3, including confirmed rare-hover choices 4–6. Known-good backup retained. 28 menu checks, 6 event checks, 112 audio checks and 20 source/integrity checks pass; ten captures are byte-identical to prior known-good captures. Updated prototype launched successfully with no startup errors. See `menu-audio-findings.md` for evidence and remaining timing/audibility limits. No other menus/gameplay reconstructed.

**Current status:** dependency installation confirmed; missing libc++.dll/libunwind.dll deployment fixed; build and 28 behavior checks pass; SDL capture mode and interactive launch succeed. Initial rendered frame matches 307,200 source-derived pixels exactly. See `runtime-fix-report.md` for details and logs. Earlier entries below retain the preparation history.

Prepared a separate C++17/SDL3 prototype, build script, CMake file, asset preparation script and 42 verified-source indexed data files. All writes are confined to native-prototype. Existing findings, extraction tools, original game files and working-copy binaries were not edited. No original executable was launched.

Implemented in source: 640×480 letterboxed rendering; recovered widget order/coordinates; hover/pressed/toggle states; inclusive hitboxes; two nominal 75 ms animations; original localized help strings; Y/N confirmation; explicit unreconstructed destinations. Text font is an explicitly marked SDL debug-font approximation. Source-level behavior checks and renderer-capture mode are included.

Dependency inspection found no compiler, CMake or SDL3 in PATH or searched common toolchain locations. Node asset preparation succeeded: 42 source-derived files. The archive parser enforces the previously verified build digest. C++ has not been compiled or run; interactive behavior and screenshots are therefore not verified. No dependencies were downloaded or installed. An approval question for project-local LLVM-MinGW and SDL3 is pending.

Next: acquire official portable packages under deps, compile, fix any build/runtime issues, execute behavior checks and capture mode, inspect actual renderer screenshots, then launch for manual testing. Do not treat this source-only milestone as a successful native-menu run.

## Approved installation attempt

The user approved local LLVM-MinGW and SDL3 installation. Download attempts failed before any package was received: PowerShell Invoke-RestMethod could not connect to api.github.com; curl returned error 7 connecting to github.com:443. The session's restricted network access prevents dependency acquisition. There were no compilation or runtime errors to report because neither stage could start.

Saved `install-local-deps.ps1` for execution in an internet-enabled PowerShell session. It selects releases only from the official repositories, verifies GitHub-published SHA256 digests, rejects unsafe archive paths, extracts locally and invokes the existing build/self-test script. Its PowerShell syntax parses successfully; network/install execution remains untested. No additional approval is required for the already authorized installation.

Verified all 26 original game files and all 26 working copies against the saved hashes; all remain unchanged. All 42 prepared asset files match their manifest. Re-ran the 46 source-byte image checks using an in-memory copy of the existing test with only its output report redirected to native-prototype; all passed. Direct invocation first refused to overwrite the existing findings report with EEXIST, preserving that report as intended. Reports: `verification-after-download-attempt.json`, `asset-validation-recheck.json`, `deps/download-attempt-report.json`.
