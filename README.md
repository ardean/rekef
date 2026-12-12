# rekef

Native Linux build of the Xbox 360 Live Arcade game A Kingdom for Keflings, made with [ReXGlue](https://github.com/rexglue/rexglue-sdk) 0.14.0.

This repository holds only the project: build files, hooks, the menu patch tool and notes. It contains no game code, no game data and no keys. You need your own copy of the XBLA package (title `584108DB`, content `80EB5221…`), obtained legally, for example from your own console.

```sh
REXSDK=/path/to/rexglue-sdk-0.14.0/linux-amd64 ./setup /path/to/package /path/to/title-update-2
./play
```

`./setup` extracts the package into `assets/`, builds the game and the patch tools, patches the menu files, and adds an app-menu entry. The optional second argument is Title Update 2 (`TU_…O2`): it patches `default.xex` and mounts the update's block files so the DLC kingdom map select works. Run it again without arguments after a code change. `rekef-patch` keeps the stock files in `assets/.stock/`, checks them against the package's MD5, and rebuilds the patched files from them every time, so nothing patched is ever patched twice. Settings for one machine (SDK path, compilers, flags) go in `local.env`, which git ignores. See [build](docs/build.md).

The game starts as the trial. rekef has no Xbox Live license service. If you bought the full game, pick Unlock Full Game in the pause menu and answer Yes: the game saves `license_mask = 1` in `~/.config/rekef/rekef.toml` and restarts (see [settings](docs/settings.md)).

DLC: put your Kingdom Pack files (the STFS packages) in `~/.local/share/rekef/dlc`. Each start installs the new ones, and a pack taken out of the folder is removed. The packs add maps (Orchard, Crossroads, Relic, Central). They need Title Update 2. See [title](docs/title.md).

Notes are split under [docs/](docs/findings.md): [build](docs/build.md), [launch](docs/launch.md), [settings](docs/settings.md), [language](docs/language.md), [title](docs/title.md), [block files](docs/blockfiles.md), and the [menu](docs/menu.md).

## Legal

rekef is an unofficial fan project. It is not affiliated with or endorsed by NinjaBee, Microsoft or Xbox. A Kingdom for Keflings and all related names, game code and assets belong to their owners.

Codegen translates your `default.xex` into C++ under `generated/` during the build, so a built `rekef` binary contains the game's code. Git ignores `generated/`, `out/`, `assets/` and `.package/`. Do not commit or share them, or a built binary.

rekef's own code is under the BSD 3-Clause license ([LICENSE](LICENSE)). The ReXGlue SDK has its own license (BSD 3-Clause, with parts derived from Xenia).
