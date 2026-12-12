# Title

| | |
| --- | --- |
| Title | A Kingdom for Keflings |
| Title ID | `584108DB` (ArcadeInfo `1480657115`) |
| Base package | LIVE, content type `0x000D0000` (Arcade title), 71282688 bytes |
| Content ID | `80EB522173928C49E4E32A567E408CC07301A91658` |

`rexglue vfs dump` extracts the STFS/LIVE package. `extract-xiso` does not. The dump’s `default.xex` is 4890624 bytes. `assets/` is that dump.

Kingdom Pack 1 (`9A7C88D4…`) and Kingdom Pack 2 (`B2BF5998…`) are DLC packages: content type `0x00000002`, 61440 bytes each. Title Update #1 (`TU_1C4226R_…G2`) and #2 (`TU_1C4226R_…O2`) are content type `0x000B0000`. All have title ID `584108DB`. rekef does not load any of them yet.

`default.xex` is XEX2, encryption normal, compression basic. Reading it as a flat file will not find strings. Decode it with the SDK (`IFileSystemFactory::ParseXEX` then `Decode`). Image base `0x82000000`, decoded size 5242880. Guest address = file offset + base. A throwaway decoder needs `-DREX_PHYSICAL_OFFSET_IN_CODE=0` and the same `--gcc-install-dir` as the game. See [build.md](build.md).

`STR_DOWNLOAD_CONTENT` is in that decoded image at guest `0x8206D788`, next to the `gui/front_end/scr_*.slb` paths. It is not in the menu script. See [menu.md](menu.md).
