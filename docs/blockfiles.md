# Block files

`Full_Init.blk`, `Full_Audio.blk`, and `Full_Buildings.blk` are uncompressed archives. `Full_Game.blk.bz2` and the font and anim `.bz2` files are chunked bzip2, not one raw bzip2 stream. The magic is `06 00 00 00`, then:

```text
u32 LE  kind = 6
u32 LE  total uncompressed size
repeat until EOF:
  u32 LE  uncompressed chunk size
  u32 LE  compressed size
  bzip2 bytes (header BZh9)
```

Decompressing from offset 16 only yields the first chunk (~6 MB). The original game block is 35530976 bytes. The language dropdown replaced `scr_DLC_options.slb` and the archive is now larger.

The uncompressed image is a directory. A `0x20`-byte header, then `0x60`-byte entries:

```text
char name[64]
u32  zero
u32  BE file offset
u32  BE size
u32  flags
u8   hash[16]     MD5 of the file bytes
```

The same filename can also appear inside a path list. The directory slot is the one whose name is NUL-padded out to 64 bytes. After editing a file, write a new MD5 into that slot. Flags on the menu scripts are `0xcccccc`.

Menu scripts are inside the game block, not loose files. Offsets in the unpacked game block, stock and after `rekef-patch` (the language script grows by `0x370` and moves the files after it):

| Script | Stock offset | Stock size | Patched offset | Patched size |
| --- | --- | --- | --- | --- |
| `gui/front_end/scr_DLC_options.slb` | `0x16a10c0` | `0xa34` | `0x16a10c0` | `0xda4` |
| `gui/front_end/scr_main.slb` | `0x16a49c0` | `0xc80` | `0x16a4d40` | `0xc80` |
| `gui/front_end/scr_options.slb` | `0x16a6d60` | `0xb6c` | `0x16a70e0` | `0xb6c` |
| `gui/HUD/scr_PauseMenu.slb` | `0x18b8500` | `0x13a8` | `0x18b8880` | `0x13a8` |

A menu script (`.slb`) starts with a header: u32 name count at `0x18`, name table pointer at `0x1c`, widget count at `0x20`, widget list pointer at `0x24`. Then come the string pool, the name table (`0x50` per button, the button's widget name first), and the widgets (a button `WBBt` is `0x84` bytes). At the end is the relocation table: `(u32 BE location, u32 BE value)` pairs, then `u32 0`, `u16 pair count`, `u16 2`, `00 c0 ff ee`. The two header pointers are the last two pairs; they are not stored at their location (that holds `0xdeadbeef` in file order). Adding buttons means updating both counts, both header pairs, and every pair after the insert. Stale header pairs crash the loader in `sub_820E9650`.

Quit strings are in `Full_Init.blk`, entry `general/code_strings.bst` (file offset `0x3c3a60`).

The log line `NtCreateFile failed` for `game:\fsxb2\gui\general\vertical_scroll_bar.spa` and `workshop_wood.spa` is a loose-path lookup. Those assets are packed in the block files. It is not, by itself, proof that the menu skin is missing.

To change a script: decompress every chunk, patch, recompress each chunk with bzip2, and write the chunk headers again. `tools/rekef_patch.cpp` does all of this from the stock copies in `assets/.stock/` (checked by MD5: `Full_Init.blk` `18cbe7e491c1873c6e8cd3e258364dfe`, `Full_Game.blk.bz2` `76368c4519c4c43618df87a140b24ef2`). It changes three files: `general/code_strings.bst`, `gui/front_end/scr_main.slb` (in place), and `gui/front_end/scr_DLC_options.slb` (grows; later files move and stay 32-byte aligned). Add a new patch there, not by hand in `assets/`, which stays untracked.
