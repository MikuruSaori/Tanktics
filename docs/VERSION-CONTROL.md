# Version-control and binary asset policy

Remote requested by the owner: `https://github.com/MikuruSaori/Tanktics.git`. The owner approved the initial 52-file source-only commit and push. GitHub repository metadata reconfirmed private visibility and the main default branch on 2026-10-16 before publishing v0.3.9. Verify visibility and authentication again before uploading if publication is delayed.

## Storage strategy

- Source code, build tools, tests and reviewed research are version-controlled in Git.
- Original commercial game assets and extracted proprietary payloads remain local, regardless of repository privacy.
- Versioned asset manifests and cryptographic hashes identify the original resources required for each source version. The initial `manifest.json` records original resource paths, sizes and SHA256 hashes; extraction tools derive local assets from those inputs. Record changed resource requirements in reviewed manifests with the corresponding source change, without embedding payloads.
- Future source files must be explicitly added to `scripts/repository-policy.json`, followed by regenerating `.gitignore` and reviewing the proposed contents. Unlisted files remain ignored by default.

## Initial proposal

Track handwritten C++/Node/Python/PowerShell, build files, tests (including the deliberately invalid text-only WAV fixture), authored research documents, and selected non-payload metadata. Generated headers and extracted game localization remain local. Build preparation now reads resource33:40 directly from the owned archive rather than requiring the excluded 546-string localization dump.

An explicit file allowlist protects against accidentally adding large binary trees with `git add .`. `.gitattributes` normalizes text and marks binary formats, but activates no LFS filters. No global Git configuration, hooks, credential storage or author identity is set.

## Asset recommendations

| Category | Initial handling | Future handling after separate approval |
|---|---|---|
| Authored source, text docs, tests, small JSON/CSV metadata | Normal Git | Continue normal Git |
| Small newly authored, owned icons or test images | None currently proposed | Normal Git if useful and reviewed |
| Large independently authored models, audio/video, textures or approved binary references | None currently proposed | Consider Git LFS, typically multi-MB files with repeated revisions |
| Original Tanktics executable, DLLs, archive, loose WAVs and other commercial data | Keep local | No upload without separate ownership/licensing/asset review |
| Extracted PNG/BMP/index/palette/WAV/model/animation/level data and screenshots showing it | Keep local | Same review as original assets; LFS is storage, not permission |
| Complete localization dumps, decompilations, REA/Ghidra snapshots and byte-bearing evidence | Keep local pending review | Review scope, proprietary content and machine paths before proposing any subset |
| Toolchains, SDK archives, runtime DLLs, generated executable, backups/caches | Keep local, regenerate | Prefer reproducible downloads/builds or separately reviewed releases, not source history |

No extracted model or level payload is proposed. The local inventory reports every file, extension, size and exclusion reason, including possible model/animation/level data in archive samples. Proprietary archives are not unpacked merely to populate Git.

## Review workflow

1. Run `node scripts/repository-review.cjs` to regenerate `.gitignore` and the local `repository-review/` manifests.
2. Inspect `repository-review/proposed-files.md`: exact paths, byte sizes and SHA256 digests. Inspect `excluded-files.csv` for every other project file; `asset-inventory.json` groups binary formats and directories.
3. With Git available, run `powershell -NoProfile -ExecutionPolicy Bypass -File scripts/configure-git.ps1 -Git <git.exe>` to initialize main and set origin. This script does not stage or contact GitHub.
4. Run Git status/check-ignore and compare the untracked set with the proposal. The review script performs this check if Git is on PATH or supplied through `GIT_EXECUTABLE`.
5. Confirm owner approval covers the concrete list before staging/committing/pushing. The initial 52 paths are approved; refresh the review after content changes. No blanket asset approval is implied by approving source.

The full excluded-file manifest remains local because it includes downloaded package contents, machine state and proprietary asset names. The review directory is not included in its own inventory; `.git/` is repository metadata, also excluded from that inventory. No files are deleted by review tooling.
