# Menu

The main menu shows **Quit** (German **Beenden**) where it used to say Return to Arcade. `rekef-patch` writes that label into `assets/`. Changing a button’s parent crashes during load, so the Xbox Live rows are hidden and switched off instead (see below).

## Quit label

`STR_EXIT_TO_ARCADE` in `general/code_strings.bst` (`Full_Init.blk`). The `STR_` id is unchanged. Each European slot was overwritten in place and closed with a UTF-16 NUL:

| Slot | Was | Now |
| --- | --- | --- |
| English | Return to Arcade | Quit |
| Spanish | Volver a Arcade | Salir |
| French | Retour vers Arcade | Quitter |
| German | Zurück zu Arcade | Beenden |
| Italian | Torna ad Arcade | Esci |

Italian was not its own NUL-terminated slot. The bytes after `Torna ad Arcade` run into the Japanese text with no `00 00` between them. `Esci` plus a NUL was written over the start of that run, which also cuts the Japanese wording out of it. Korean and Chinese did not have a clean quit slot next to these.

## Quit behavior

Return to Arcade is action `0x64` (100) on the main menu. That path calls `__imp__XamShowMarketplaceUI`. The SDK stub logs and returns, and the game then draws its own checkbox. That checkbox is the game continuing after the stub, not a working marketplace.

`src/rekef_hooks.cpp` replaces that import. `ExitTitle(kHardExit)` does not return on a guest thread, so the checkbox never appears. `OnTitleExit` then closes the window. The runtime's own prompt ("The title has exited", Restart or Exit) does not show. `GetCurrent()` needs the full `TitleRuntime` type (`rex/kernel/title_runtime.h`). `thread_state.h` only forward-declares it.

The pause menu’s Exit Game (`STR_PAUSE_EXIT_GAME`) uses the same action id on a different screen and already left cleanly (`The title exits to the dashboard`) before this hook.

Download Content uses a different action, `0x49c` (1180), and still ends in the same import. With the hook in place, that row quits too. It is still listed. See below.

## Unlock in the trial

Outside the main menu, the hook does not quit for one call: this title's own full-game offer (`r4` = 1, `r5` = `0x584108DB00000001`), which the trial's Unlock Full Game sends from the pause menu and the end-of-trial screen. The full game's Download Content sends `r4` = 0 instead. `sub_8211CE78` picks between the two with the same license check as the menus.

For that call the hook opens the game's confirm dialog, `sub_82191A30` (`gui/general/scr_confirm.slb`; `r3` = guest address of a string id, `r4` = 1, it blocks until the player answers and returns 910 for Yes). The id is `STR_PURCHASE_TO_CONTINUE`, which nothing in the XEX or a script names; `rekef-patch` writes the question into it (Chinese, Japanese, and Korean in English, since those fonts may lack the glyphs). The id string sits on the guest stack below `r1` for that call. Yes writes `license_mask = 1` to `~/.config/rekef/rekef.toml` and restarts, the same way a language change does. No returns 0 to the game.

The main-menu handler `sub_8219DC98` sets a flag while it runs, and any marketplace call made under it still quits, so Quit behaves as before. The main-menu Unlock row is hidden either way (see below).

## Rows that are still there

`scr_main.slb` is a binary scene. Buttons are `0x84`-byte records. The 4-byte parent at `+0x34` is `MAIN`. The action id is the big-endian u32 at `+0x4c` (bytes `00 00 04 1b` are `0x41b`). The tail of the file is a relocation table of file offsets. The button starts are not stored as pointers anywhere else in the script, so cutting a record out shifts every fixup. Zeroing the `WBBt` tag without a known chunk size desyncs the loader.

| Record | File offset | Id | String | Action |
| --- | --- | --- | --- | --- |
| Single Player | `0x774` | `game` | `STR_SINGLE_PLAYER` | `0x41b` (1051) + `SNGL` |
| Multiplayer | `0x7f8` | `mubt` | `STR_MULTI_PLAYER` | `0x41b` + `MULT` |
| Leaderboards | `0x87c` | `lead` | `STR_LEADERBOARDS` | `0x48a` + `LEAD` |
| Achievements | `0x900` | `achi` | `STR_ACHIEVEMENTS` | `0x48b` |
| Unlock / Download | `0x984` | `extc` | `STR_UNLOCK_FULL_GAME` | `0x49c` (1180) |
| Help & Options | `0xa08` | `opti` | `STR_OPTIONS` | `0x41b` + `OPTN` |
| Quit | `0xa8c` | `exbt` | `STR_EXIT_TO_ARCADE` | `0x64` (100) |

`0x41b` means “open this screen”. The handler compares `r4` with 1051.

Download Content is not its own button. With the license mask at 1, `extc` keeps action 1180 and the label changes from Unlock Full Game to Download Content. That relabel is `sub_8219DAF8` (`rekef_recomp.28.cpp`): it finds `extc` by name (vtable `+440`, no null check, so the widget cannot be deleted from the script) and switches it on with vtable `+84` / `+112`. The same function first scans for DLC (`sub_82103DB8`, which enumerates content type 2 and opens each pack), so `src/rekef_hooks.cpp` runs the stock function and then calls `+84` with 0, which turns the button's input off. Replacing the function without calling it leaves the DLC unseen. It does the same for Leaderboards (`lead`) and Achievements (`achi`), which need Xbox Live. `scr_main.slb` moves `opti` and `exbt` up under Multiplayer (Y `0x8f`, `0xcf`) and `lead`, `achi` and `extc` to the bottom (`0x18f`) at size 1×1, so the menu has no gap and those buttons are not drawn. Multiplayer stays: it hosts or joins a game, and Keflings has local co-op. `STR_DOWNLOAD_CONTENT` lives in the decoded XEX at guest `0x8206D788`. Blanking it leaves an empty row.

Action 1180 is handled in `rekef_recomp.38.cpp`, `.24.cpp`, `.12.cpp`, and `.9.cpp`. Each calls `sub_8211CE78` (`rekef_recomp.20.cpp`), which calls `sub_821B0078` (`rekef_recomp.28.cpp`), a tail call to `__imp__XamShowMarketplaceUI`.

`XamShowAchievementsUI` is the same kind of stub. `XamShowMessageBoxUIEx` is a real host prompt when the runtime is not headless.

Options (`scr_options.slb`) still has the `WBBtdlctbutg` row. Its label is the word for language (`STR_OPT_DLC`). `sub_821A0678` sees the `DLCS` tag and opens that row's dropdown on top of Help & Options: an options-class screen, screen id 35 (the stock DLC screen's id; 38 belongs to another screen and the open fails, leaving Help & Options switched off), script `gui/front_end/scr_DLC_options.slb`. The script is eight ordinary buttons (`ENGL`, `DEUT`, `FRAN`, `SPAN`, `ITAL`, `JAPN`, `KORE`, `CHIN`) in a narrow panel (`mCon` width 500), not the pack list and not a second full menu. It is built from the stock `scr_options.slb`; see [blockfiles.md](blockfiles.md) for the layout. A on one of those tags writes `user_language` and restarts. B is the screen's own back button and closes the dropdown.

The pause script (`gui/HUD/scr_PauseMenu.slb`) has resume, options, leaderboards (`lead`), achievements (`ache`), unlock (`unlk`), save, load, and exit. The buttons sit in a list at screen `+10504`. `sub_821A3060` takes `unlk` out of that list in the full game (and `load` in the trial) with `sub_820F74F0(list, button)`, which switches the button off and closes the gap. `src/rekef_hooks.cpp` runs it, then removes `lead` and `ache` the same way. In the trial `unlk` stays and asks whether you own the full game (see Unlock in the trial). The pause script itself is stock.

Rewriting the parent at `+0x34` from `MAIN` to `NONE`, or to another button’s id (`game`, `htop`, `retu`), crashes at load. The fault is a guest read of address `0x30` in `sub_820C89A8` (`rekef_recomp.36.cpp`): the new parent does not resolve, and the loader uses the null object.
