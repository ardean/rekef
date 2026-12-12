# Launch

From the project directory:

```sh
./play
```

That finds the Xbox pad (it skips the virtual mouse) and starts the window. The same command is the application **A Kingdom for Keflings**.

Settings, including the language, are in [settings.md](settings.md).

`./play` refuses to start a second copy. It needs `assets/default.xex` and a built `out/build/linux-amd64/RelWithDebInfo/rekef`.

## What the script sets

Some input tools add a virtual mouse as `js0`, ahead of the pad. Without `SDL_JOYSTICK_DEVICE`, that mouse becomes guest user 0.

```text
SDL_JOYSTICK_HIDAPI=0
SDL_JOYSTICK_LINUX_CLASSIC=1
SDL_JOYSTICK_DEVICE=/dev/input/jsN
REX_HID_BACKGROUND_INPUT=true
```

HIDAPI stays off. ReXGlue’s SDL logs `Couldn't initialize hidapi` and then lists no pads. `REX_HID_BACKGROUND_INPUT` matters under Wayland, or the pad goes quiet when the window is not focused. The catch: the pad also drives the game while another window has focus. To try without it, run `REX_HID_BACKGROUND_INPUT=false ./play`. If the pad then works once the window is focused, that setting can become the default.

The unlock check is `sub_821081A8` in `generated/default/rekef_recomp.60.cpp`. It calls `XamContentGetLicenseMask` and treats the game as full only when the mask is **exactly 1**. rekef has no Xbox Live license service, so the mask comes from `kernel.license_mask` (default `0`, the trial). If you bought the full game, open the pause menu in the trial, pick Unlock Full Game, and answer Yes: that writes `1` to `~/.config/rekef/rekef.toml` and restarts (see [menu.md](menu.md)). Setting it in the file by hand does the same. See [settings.md](settings.md).

## Saves

`./play` passes `--app.user_root=~/.local/share/rekef/user` and `--app.cache_root=~/.local/share/rekef/cache`. When `update/` holds Title Update 2, it also passes `--title.update_root`. Saves (`B13EBABEBABEBABE/584108DB/…`) and the profile live in `user/`, the shader cache beside it, all outside the build tree. DLC packages go in `~/.local/share/rekef/dlc` (`--rekef.dlc_root`, see [title.md](title.md)). Another launcher can run the binary with the same folders through `REX_APP_USER_ROOT`, `REX_APP_CACHE_ROOT`, `REX_REKEF_DLC_ROOT`, `REX_TITLE_GAME_ROOT` and `REX_TITLE_UPDATE_ROOT`, and run `./setup` with `REKEF_DESKTOP=0` so the app menu entry keeps pointing at this checkout. The SDK default was `out/build/linux-amd64/RelWithDebInfo/user`. On the first start, `./play` copies that folder over and leaves the old one where it is.

Each day's first start writes `~/.local/share/rekef/backups/saves-YYYY-MM-DD.tar.gz` (the shader cache is left out). Old backups are kept. To restore one, quit the game and unpack it into `~/.local/share/rekef`.

Start it from a desktop session. A background job in a shell that closes dies with the shell’s process group, which looks like a crash.
