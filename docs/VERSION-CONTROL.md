# Source and asset policy

This repository contains authored source code, build scripts, and technical documentation for the Tanktics port.

Original game files, extracted artwork, music, videos, generated headers and caches, downloaded dependencies, compiled applications, saves, settings, and raw test captures are kept out of Git.

## Contributing files

The tracked-file allowlist is `scripts/repository-policy.json`. When adding an authored file, add its path to that list and run:

```powershell
node scripts/repository-review.cjs
```

Review the resulting `.gitignore` changes before committing. Do not force-add original assets or local runtime data.

## Development branches

The current Windows and Android implementations are linked in the [project map](PROJECT-MAP.md). Obsolete branch names are removed once their commits are preserved in current branches. Branches with unique work and milestone tags are retained as recovery points. A source checkpoint does not necessarily identify a packaged release.

See the [build guide](BUILD.md) for runtime requirements and the [README](../README.md) for the project overview.
