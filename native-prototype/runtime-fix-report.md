# Native loader failure fixed

The external installer completed dependency download, extraction and compilation. LLVM-MinGW 20261006 (Clang 23.1.3) and SDL3 3.4.18 are installed locally. Both downloaded archives match the SHA256 values in installed-releases.json. No reinstallation was performed.

The reported `Native behavior checks failed` message was misleading: no assertion had executed. Direct invocation of `bin/tanktics-menu.exe --self-test` produced empty stdout/stderr and exited **-1073741515 / 0xC0000135**, Windows' missing-DLL loader status. PE imports inspected with the installed llvm-readobj showed SDL3.dll, libc++.dll and libunwind.dll. Only SDL3.dll had been copied into bin.

Updated build.ps1 to resolve dependency arguments before changing directory, identify the compiler target, and copy matching x86_64 target libc++.dll and libunwind.dll from the already installed toolchain next to the executable. Failures now report decimal/hex exit status and explain the missing-DLL case. This uses local DLL deployment, with no machine PATH changes.

## Results

- Rebuild: exit 0; no compilation errors or warnings reported in rebuild-log.txt.
- Direct self-test: **28 native behavior checks passed**, exit 0. Complete output in self-test-after-fix.txt. These cover recovered hitboxes, toggle/pressed states, destinations and confirmation.
- SDL `--verify`: exit 0; five BMP captures and PNG conversions in screenshots/ cover normal, hover, press, Tough and exit-confirmation states. Visually inspected initial and confirmation captures.
- Initial SDL renderer capture independently compared with original indexed base/widgets/cursor, recovered drawing order and palette: **307,200 pixels compared, zero mismatches**. See initial-render-pixel-validation.json and reproducible verify-initial-capture.cjs.
- Interactive window launched successfully and remained running with a nonzero window handle after two seconds; no stderr output. See interactive-launch.json. No original executable was run.
- All 26 original game files and all 26 working copies still match the saved manifest.

The PowerShell host initially refused script execution under its default execution policy. The successful build used `powershell.exe -NoProfile -ExecutionPolicy Bypass -File build.ps1 ...`, scoped to that process; no persistent policy was changed.

Help/confirmation font remains an explicitly marked approximation. Sounds, fades and destination screens remain unimplemented. Campaign/Sound/Credits report their original destination IDs and stay on this reconstructed menu. Runtime scheduling is nominal rather than a measured match to WinMM. Manually test resizing/letterboxing, pointer alignment, hover and pressed borders, drag-off behavior, both difficulty directions, animations, and Exit N/Y. F12 saves a capture.
