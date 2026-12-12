# Title

| | |
| --- | --- |
| Title | A Kingdom for Keflings |
| Title ID | `584108DB` (ArcadeInfo `1480657115`) |
| Base package | LIVE, content type `0x000D0000` (Arcade title), 71282688 bytes |
| Content ID | `80EB522173928C49E4E32A567E408CC07301A91658` |

`rexglue vfs dump` extracts the STFS/LIVE package. `extract-xiso` does not. The dump’s `default.xex` is 4890624 bytes. `assets/` is that dump.

Kingdom Pack 1 (`9A7C88D4…`) and Kingdom Pack 2 (`B2BF5998…`) are DLC packages: content type `0x00000002`, 61440 bytes each. Title Update #1 (`TU_1C4226R_…G2`) and #2 (`TU_1C4226R_…O2`) are content type `0x000B0000`. All have title ID `584108DB`.

Each Kingdom Pack holds only `pack.text` and a 416-byte `blockfiles/map_pack_N.blk` that names `map_pack_N/map_pack_N.slb`. The `rekef.dlc_root` setting (`./play` passes `~/.local/share/rekef/dlc`) is a folder of such packages. Before the guest starts, `src/dlc.cpp` installs each one that is not installed yet with the SDK's `IContentManager::InstallContent` (into `user/0000000000000000/584108DB/00000002/`) and deletes installed DLC whose package is no longer in the folder. A folder that cannot be read changes nothing. In the full game the main menu (`sub_8219DAF8` → `sub_82103DB8` → `sub_82103A88`) enumerates content type 2 and opens each pack as `content`. The trial does not look for DLC.

Both title updates carry a `default.xexp` (a patch to the executable) next to new `Title_Update.blk` and font files. Codegen reads only the original `default.xex` and cannot apply an `.xexp`, and the new data without the patched code is not safe to mount, so rekef does not use title updates (`title.update_root` stays empty).

`default.xex` is XEX2, encryption normal, compression basic. Reading it as a flat file will not find strings. Decode it with the SDK (`IFileSystemFactory::ParseXEX` then `Decode`). Image base `0x82000000`, decoded size 5242880. Guest address = file offset + base. A throwaway decoder needs `-DREX_PHYSICAL_OFFSET_IN_CODE=0` and the same `--gcc-install-dir` as the game. See [build.md](build.md).

`STR_DOWNLOAD_CONTENT` is in that decoded image at guest `0x8206D788`, next to the `gui/front_end/scr_*.slb` paths. It is not in the menu script. See [menu.md](menu.md).
