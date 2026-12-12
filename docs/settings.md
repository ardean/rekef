# Settings

Language is a row in the game's own **Help & Options** menu. The row is named Language, Sprache, Idioma, Langue, or Lingua. **A** opens the dropdown: English, Deutsch, Français, Español, Italiano, Japanese, Korean, Chinese. The stick moves the highlight the same way as the other menus. **A** on a language starts the game again in that language. **B** closes the dropdown and keeps the current one.

The same choice is stored in `~/.config/rekef/rekef.toml`, which is not in the repo. Delete that file to stay on English.

```toml
[kernel]
user_language = 3
# 0 trial. Set 1 only if you bought the full game on Xbox Live.
license_mask = 0

[ui]
fullscreen = true

[hid]
vibration = true
```

`user_language` is the `XLanguage` id from [language.md](language.md). `license_mask` is `0`, the trial. If you bought the full game on Xbox Live, set it to `1` (the title treats any other value as the trial). Unlock Full Game in the trial's pause menu asks, and Yes writes `1` and restarts. The game writes the value back unchanged when you pick a language. Fullscreen and vibration are in the file only. `./play` does not set the language, so the file is the one that wins. A value on the command line or in `REX_…` overrides the file.
