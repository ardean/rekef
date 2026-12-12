# Language

Not English-only. `assets/ArcadeInfo.xml` has title text for English (the default block), `es-es`, `fr-fr`, `de-de`, `it-it`, `ja-jp`, `ko-kr`, and `zh-tw`.

`kernel.user_language` is a u32 `XLanguage` id. The SDK default is `1` (English) and the setting is `kLockedInGame`. `0` follows the host locale.

| Id | Language |
| --- | --- |
| 1 | English |
| 2 | Japanese |
| 3 | German |
| 4 | French |
| 5 | Spanish |
| 6 | Italian |
| 7 | Korean |
| 8 | Traditional Chinese |

An id this title does not ship logs `kernel.user_language {} is not a title language, using English`. An unknown key logs `no setting named {}`. A value the file layer cannot set logs `cannot be set from the config file, so it is ignored`.

The project default stays English. `src/main.cpp` points `app.config_file` at `~/.config/rekef/rekef.toml` and loads it at `SettingLayer::kFile` when the file exists, so a missing file stays English. Command line `--kernel.user_language=N` and `REX_KERNEL_USER_LANGUAGE` override the file. The file is outside the repo. Do not commit it.

Change it in the game under Help & Options, the language row. That opens a dropdown. A on a language starts the game again. B closes it. Or edit the file. See [settings.md](settings.md).

Menu strings live in `assets/fsxb2/blockfiles/Full_Init.blk`, file `general/code_strings.bst`:

```text
u16 1, u16 3
u32 strings (289), u32 slots (2601 = 289 × 9), u32 columns (9)
char codes[18]   XX EN SP FR GE IT CH JP KR
u16 pad
u32 BE offset[slots]   at 0x24, ends where the first string starts
UTF-16BE strings, NUL-terminated
```

Each string is 9 slots in a row: the `STR_…` id, then English, Spanish, French, German, Italian, Traditional Chinese, Japanese, Korean. Do not assume the column index equals the `XLanguage` id. A new text has to fit before the next slot starts, or the slot's offset can point at another slot with the same text. The directory entry's MD5 has to be recomputed after the edit.

`tools/rekef_patch.cpp` (`kTexts`) holds every changed string: Quit for Return to Arcade, the word for Language on the options row (`STR_OPT_DLC`) and as the dropdown title (`STR_SURE_QUIT`), and the eight language names on dead ids (`STR_SCROLL_UP_DOWN`, `STR_COULDNT_OPEN`, `STR_COULDNT_READ`, `STR_CANCELING`, `STR_LOAD_GAME_COL1`, `STR_TECH_LEVEL`, `STR_JOIN_GAME_COL1`, `STR_WORKSHOP_TITLE`; none is referenced by the XEX or a script). The Chinese, Japanese, and Korean columns get the native word where the font has it. The trial's unlock question goes on `STR_PURCHASE_TO_CONTINUE`, another dead id. See [blockfiles.md](blockfiles.md) and [menu.md](menu.md).
