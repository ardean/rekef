// rekef - ReXGlue Recompiled Project
//
// Guest addresses the hooks use. Title Update 2 rebuilds default.xex, so every
// function and global moves. CMake sets REKEF_TITLE_UPDATE=2 when assets/ holds
// the update (see ./setup). The generated code only declares the functions of
// the executable it was made from, so a mismatch fails the build.

#pragma once

#if REKEF_TITLE_UPDATE == 2
#define REKEF_MAIN_MENU_SETUP sub_821BAD30
#define REKEF_MAIN_MENU_ACTION sub_821BAF08
#define REKEF_PAUSE_SETUP sub_821C0A40
#define REKEF_OPTIONS_ACTION sub_821BDFD0
#define REKEF_OPTIONS_SCREEN_SETUP sub_821BDD30
#define REKEF_LIST_REMOVE sub_8210CBB8
#define REKEF_ALLOC sub_82419670
#define REKEF_SCREEN_INIT sub_821BDB78
#define REKEF_CONFIRM sub_821AE160
#define REKEF_AVATAR_START sub_820A0A60
#define REKEF_AVATAR_ASSETS sub_820A03A0
#define REKEF_LETTERBOX_SETUP sub_821B9AD0
#define REKEF_GIANT_SELECT_INIT sub_821AA8A0
#define REKEF_GIANT_SELECT_SETUP sub_821AE490
#define REKEF_GIANT_APPLY sub_821A3488
#define REKEF_GIANT_AVATAR_ACTION sub_821AA768
#define REKEF_MATCH_SCREEN_INIT sub_821C99A0
// Pointer to the avatar object. Its child at +124 is the widget the match
// screen reads; rekef has no dashboard avatar, so that child stays null.
#define REKEF_AVATAR_OBJECT 0x824DEBE0u
#define REKEF_UI_ROOT 0x824DEBC4u
#define REKEF_DLC_SCREEN_PATH 0x82085AF0u
#define REKEF_DLC_SCREEN_ID 36u
// Current giant index on the giant-select screen (0 Grant, 1 Maia, 2 Trevor;
// 4 is the broken avatar "You"/"Sie" slot).
#define REKEF_GIANT_INDEX_OFF 10512u
#define REKEF_GIANT_AVATAR_INDEX 4u
#define REKEF_GIANT_GRANT_INDEX 0u
// Continue callback used at the end of the avatar confirm path
// (object at this slot, method at +348).
#define REKEF_GIANT_CONTINUE_SLOT 0x824DF14Cu
#else
#define REKEF_MAIN_MENU_SETUP sub_8219DAF8
#define REKEF_MAIN_MENU_ACTION sub_8219DC98
#define REKEF_PAUSE_SETUP sub_821A3060
#define REKEF_OPTIONS_ACTION sub_821A0678
#define REKEF_LIST_REMOVE sub_820F74F0
#define REKEF_ALLOC sub_823F8538
#define REKEF_SCREEN_INIT sub_821A0220
#define REKEF_CONFIRM sub_82191A30
#define REKEF_MATCH_SCREEN_INIT sub_821AB360
// Same slot as Title Update 2's avatar object, before the update moved it.
#define REKEF_AVATAR_OBJECT 0x82483AD8u
#define REKEF_UI_ROOT 0x82483AC0u
#define REKEF_DLC_SCREEN_PATH 0x8206E2B0u
#define REKEF_DLC_SCREEN_ID 35u
#endif

#define REKEF_ORIGINAL_(name) __imp__##name
#define REKEF_ORIGINAL(name) REKEF_ORIGINAL_(name)
