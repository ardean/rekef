// rekef - ReXGlue Recompiled Project

#include "generated/default/rekef_funcs.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

#include <rex/app/app.h>
#include <rex/kernel/thread_state.h>
#include <rex/kernel/title_exit.h>
#include <rex/kernel/title_runtime.h>
#include <rex/ppc/hook.h>
#include <rex/settings_registry.h>

#include "addresses.h"
#include "settings_menu.h"

extern "C" void REKEF_ORIGINAL(REKEF_OPTIONS_ACTION)(PPCContext& ctx, u8* base);
extern "C" void REKEF_ORIGINAL(REKEF_PAUSE_SETUP)(PPCContext& ctx, u8* base);
extern "C" void REKEF_ORIGINAL(REKEF_MAIN_MENU_ACTION)(PPCContext& ctx, u8* base);
extern "C" void REKEF_ORIGINAL(REKEF_MAIN_MENU_SETUP)(PPCContext& ctx, u8* base);

// Main menu, full game: the stock code scans for DLC, then relabels the extc
// button to Download Content and enables it. Its action ends in the
// marketplace, so the button is switched off after the stock code runs.
// Leaderboards and Achievements need Xbox Live and are switched off too.
// scr_main.slb puts all three below Quit.
REX_HOOK_RAW(REKEF_MAIN_MENU_SETUP) {
  const rex::u32 screen = ctx.r3.u32;
  REKEF_ORIGINAL(REKEF_MAIN_MENU_SETUP)(ctx, base);
  PPCContext saved = ctx;
  for (const rex::u32 name : {0x65787463u /* extc */, 0x6c656164u /* lead */, 0x61636869u /* achi */}) {
    ctx.r3.u64 = screen;
    ctx.r4.u64 = name;
    REX_CALL_INDIRECT_FUNC(REX_LOAD_U32(REX_LOAD_U32(screen) + 440));
    const rex::u32 button = ctx.r3.u32;
    if (button != 0) {
      ctx.r3.u64 = button;
      ctx.r4.u64 = 0;
      REX_CALL_INDIRECT_FUNC(REX_LOAD_U32(REX_LOAD_U32(button) + 84));
    }
  }
  ctx = saved;
}

// Pause menu: the stock code takes Unlock out of the button list in the full
// game; in the trial it stays and asks whether the player owns the game (see
// the marketplace hook). Leaderboards and Achievements need Xbox Live and go
// the same way as Unlock. REKEF_LIST_REMOVE does nothing for a button that is
// no longer in the list.
REX_HOOK_RAW(REKEF_PAUSE_SETUP) {
  const rex::u32 screen = ctx.r3.u32;
  REKEF_ORIGINAL(REKEF_PAUSE_SETUP)(ctx, base);
  PPCContext saved = ctx;
  for (const rex::u32 name : {0x6c656164u /* lead */, 0x61636865u /* ache */}) {
    ctx.r3.u64 = screen;
    ctx.r4.u64 = name;
    REX_CALL_INDIRECT_FUNC(REX_LOAD_U32(REX_LOAD_U32(screen) + 440));
    if (ctx.r3.u32 != 0) {
      ctx.r4.u64 = ctx.r3.u64;
      ctx.r3.u64 = REX_LOAD_U32(screen + 10504);
      REKEF_LIST_REMOVE(ctx, base);
    }
  }
  ctx = saved;
}

namespace {

struct Language {
  char tag[5];
  rex::u32 id;
};

// Tags on the language screen. Same order as the rows, top to bottom.
constexpr Language kLanguages[] = {
    {"ENGL", 1},
    {"DEUT", 3},
    {"FRAN", 4},
    {"SPAN", 5},
    {"ITAL", 6},
    {"JAPN", 2},
    {"KORE", 7},
    {"CHIN", 8},
};

bool g_restarting = false;
bool g_main_menu_action = false;

// Dropdown on the language row. Same button highlight as Help & Options, drawn
// on top of that menu. A on a language is what restarts. B closes it.
void OpenLanguageDropdown(PPCContext& ctx, u8* base) {
  PPCContext saved = ctx;
  const rex::u32 parent = saved.r3.u32;
  ctx.r3.s64 = 10504;
  REKEF_ALLOC(ctx, base);
  const rex::u32 screen = ctx.r3.u32;
  if (screen == 0) {
    ctx = saved;
    return;
  }
  ctx.r3.u64 = screen;
  ctx.r4.s64 = 0;
  REKEF_SCREEN_INIT(ctx, base);

  constexpr rex::u32 kRootSlot = REKEF_UI_ROOT;
  constexpr rex::u32 kScriptPath = REKEF_DLC_SCREEN_PATH;
  // The id the stock DLC screen used here. The next ids belong to other screens.
  constexpr rex::u32 kScreenId = REKEF_DLC_SCREEN_ID;
  const rex::u32 widget = parent - 112;
  const rex::u32 widget_vt = REX_LOAD_U32(widget);
  ctx.r3.u64 = widget;
  REX_CALL_INDIRECT_FUNC(REX_LOAD_U32(widget_vt + 576));
  const bool child = (ctx.r3.u32 & 0xFF) != 0;

  const rex::u32 root = REX_LOAD_U32(kRootSlot);
  const rex::u32 root_vt = REX_LOAD_U32(root);
  if (child) {
    const rex::u32 set_flag = REX_LOAD_U32(widget_vt + 84);
    ctx.r3.u64 = widget;
    ctx.r4.u64 = 0;
    REX_CALL_INDIRECT_FUNC(set_flag);
    ctx.r3.u64 = root;
    ctx.r4.u64 = kScriptPath;
    ctx.r5.u64 = screen;
    ctx.r6.u64 = kScreenId;
    REX_CALL_INDIRECT_FUNC(REX_LOAD_U32(root_vt + 184));
    ctx.r3.u64 = widget;
    ctx.r4.u64 = 1;
    REX_CALL_INDIRECT_FUNC(set_flag);
  } else {
    ctx.r3.u64 = root;
    ctx.r4.u64 = kScriptPath;
    ctx.r5.u64 = 0;
    ctx.r6.u64 = 0;
    ctx.r7.u64 = screen;
    ctx.r8.u64 = 1;
    ctx.r9.u64 = kScreenId;
    REX_CALL_INDIRECT_FUNC(REX_LOAD_U32(root_vt + 176));
  }
  ctx = saved;
}

rex::u32 LanguageId(const char* tag) {
  for (const Language& language : kLanguages) {
    if (std::memcmp(tag, language.tag, 4) == 0) {
      return language.id;
    }
  }
  return 0;
}

}  // namespace

// Help & Options, the language row. A opens the dropdown. A on a language
// writes it and starts the game again. B closes the dropdown.
REX_HOOK_RAW(REKEF_OPTIONS_ACTION) {
  constexpr rex::u32 kOpenScreen = 1051;
  if (ctx.r4.u32 == kOpenScreen && ctx.r5.u32 != 0) {
    const char* tag = reinterpret_cast<const char*>(base + ctx.r5.u32);
    if (std::memcmp(tag, "DLCS", 4) == 0) {
      OpenLanguageDropdown(ctx, base);
      return;
    }
    if (const rex::u32 id = LanguageId(tag); id != 0 && !g_restarting) {
      if (SetRekefLanguage(id)) {
        g_restarting = true;
        rex::app::RequestRestart();
      }
      return;
    }
  }
  REKEF_ORIGINAL(REKEF_OPTIONS_ACTION)(ctx, base);
}

// Main-menu actions. Quit (formerly Return to Arcade) reaches the
// marketplace from here and has to leave the game.
REX_HOOK_RAW(REKEF_MAIN_MENU_ACTION) {
  g_main_menu_action = true;
  REKEF_ORIGINAL(REKEF_MAIN_MENU_ACTION)(ctx, base);
  g_main_menu_action = false;
}

#if REKEF_TITLE_UPDATE == 2
extern "C" void REKEF_ORIGINAL(REKEF_LETTERBOX_SETUP)(PPCContext& ctx, u8* base);
extern "C" void REKEF_ORIGINAL(REKEF_OPTIONS_SCREEN_SETUP)(PPCContext& ctx, u8* base);
extern "C" void REKEF_ORIGINAL(REKEF_GIANT_SELECT_INIT)(PPCContext& ctx, u8* base);
extern "C" void REKEF_ORIGINAL(REKEF_GIANT_SELECT_SETUP)(PPCContext& ctx, u8* base);
extern "C" void REKEF_GIANT_APPLY(PPCContext& ctx, u8* base);

// Title Update 2 starts the Xbox LIVE avatar at boot (XAM ordinals 1500 and
// up). The avatar comes from the console dashboard, which rekef does not have.
// On a failed start the game says a system update is needed and launches the
// dashboard. Here the start reports success and leaves the avatar manager's
// ready flag (+120) clear, so the game runs without the avatar giant.
REX_HOOK_RAW(REKEF_AVATAR_START) {
  ctx.r3.u64 = 0;
}

REX_HOOK_RAW(REKEF_AVATAR_ASSETS) {
  ctx.r3.u64 = 0;
}

// The language dropdown reuses the options screen. Title Update 2's setup
// looks up the sound row ("ssnd") and reads it with no null check. That row
// is not in the language list, so choosing the language crashes. Help &
// Options still has the row and keeps the stock setup.
REX_HOOK_RAW(REKEF_OPTIONS_SCREEN_SETUP) {
  const rex::u32 screen = ctx.r3.u32;
  if (screen == 0 || REX_LOAD_U32(screen) == 0) {
    return;
  }
  PPCContext saved = ctx;
  ctx.r4.u64 = 0x73736E64u;  // ssnd
  REX_CALL_INDIRECT_FUNC(REX_LOAD_U32(REX_LOAD_U32(screen) + 440));
  const bool ok = ctx.r3.u32 != 0;
  ctx = saved;
  if (!ok) {
    return;
  }
  REKEF_ORIGINAL(REKEF_OPTIONS_SCREEN_SETUP)(ctx, base);
}

// The cut-scene letterbox setup has no null checks. Some screens have a
// container named cntr without the letterbox children; the stock code then
// reads a null widget and crashes. Skip when the letterbox widgets are absent.
REX_HOOK_RAW(REKEF_LETTERBOX_SETUP) {
  const rex::u32 screen = ctx.r3.u32;
  if (screen == 0 || REX_LOAD_U32(screen) == 0) {
    return;
  }
  PPCContext saved = ctx;
  ctx.r4.u64 = 0x636e7472u;  // cntr
  REX_CALL_INDIRECT_FUNC(REX_LOAD_U32(REX_LOAD_U32(screen) + 440));
  const rex::u32 cntr = ctx.r3.u32;
  if (cntr == 0 || REX_LOAD_U32(cntr) == 0) {
    ctx = saved;
    return;
  }
  ctx.r3.u64 = cntr;
  ctx.r4.u64 = 0x74626964u;  // tbid
  REX_CALL_INDIRECT_FUNC(REX_LOAD_U32(REX_LOAD_U32(cntr) + 440));
  const bool ok = ctx.r3.u32 != 0;
  ctx = saved;
  if (!ok) {
    return;
  }
  REKEF_ORIGINAL(REKEF_LETTERBOX_SETUP)(ctx, base);
}

namespace {

void PreferStockGiant(u8* base, rex::u32 screen) {
  if (screen != 0) {
    REX_STORE_U32(screen + REKEF_GIANT_INDEX_OFF, REKEF_GIANT_GRANT_INDEX);
  }
}

}  // namespace

// Stock init always opens on the avatar slot (index 4). That giant cannot be
// selected without a real Xbox avatar, so A appears to do nothing. Start on
// Grant instead.
REX_HOOK_RAW(REKEF_GIANT_SELECT_INIT) {
  const rex::u32 screen = ctx.r3.u32;
  REKEF_ORIGINAL(REKEF_GIANT_SELECT_INIT)(ctx, base);
  PreferStockGiant(base, screen);
}

// Keep the selection on Grant if something put it back on the avatar slot.
// The avatar object itself stays: the match screen reads a child of it, and
// clearing the object crashes when play starts.
REX_HOOK_RAW(REKEF_GIANT_SELECT_SETUP) {
  const rex::u32 screen = ctx.r3.u32;
  REKEF_ORIGINAL(REKEF_GIANT_SELECT_SETUP)(ctx, base);
  PreferStockGiant(base, screen);
}

// A on "You"/"Sie" runs this instead of a working confirm. Apply Grant and use
// the same continue callback the avatar path ends with.
REX_HOOK_RAW(REKEF_GIANT_AVATAR_ACTION) {
  const rex::u32 screen = ctx.r3.u32;
  PreferStockGiant(base, screen);
  PPCContext saved = ctx;
  ctx.r4.u64 = REKEF_GIANT_GRANT_INDEX;
  REKEF_GIANT_APPLY(ctx, base);
  const rex::u32 cont = REX_LOAD_U32(REKEF_GIANT_CONTINUE_SLOT);
  if (cont != 0) {
    const rex::u32 fn = REX_LOAD_U32(cont + 348);
    if (fn != 0) {
      ctx.r3.u64 = REKEF_GIANT_CONTINUE_SLOT;
      REX_CALL_INDIRECT_FUNC(fn);
    }
  }
  ctx = saved;
}
#endif

namespace {

// The match screen reads byte +10460 of the avatar child at +124, and only the
// store just above that read checks for null. Without a dashboard avatar the
// child is missing and the read crashes as play starts. A stand-in whose byte
// is 1 takes the path that skips the missing "Actc" widget.
rex::u32 AvatarStandIn(u8* base) {
  const rex::u32 parent = REX_LOAD_U32(REKEF_AVATAR_OBJECT);
  if (parent == 0 || REX_LOAD_U32(parent + 124) != 0) {
    return 0;
  }
  constexpr rex::u32 kSize = 10600;
  PPCContext alloc = {};
  alloc.r3.u64 = kSize;
  REKEF_ALLOC(alloc, base);
  const rex::u32 block = alloc.r3.u32;
  if (block == 0) {
    return 0;
  }
  std::memset(base + block, 0, kSize);
  base[block + 10460] = 1;
  REX_STORE_U32(parent + 124, block);
  return parent;
}

}  // namespace

extern "C" void REKEF_ORIGINAL(REKEF_MATCH_SCREEN_INIT)(PPCContext& ctx, u8* base);

REX_HOOK_RAW(REKEF_MATCH_SCREEN_INIT) {
  const rex::u32 parent = AvatarStandIn(base);
  REKEF_ORIGINAL(REKEF_MATCH_SCREEN_INIT)(ctx, base);
  if (parent != 0) {
    REX_STORE_U32(parent + 124, 0);
  }
}

// Every marketplace call ends here. In the trial, Unlock Full Game (pause
// menu, end of the trial) asks for this title's own offer: rekef has no
// Xbox Live, so the game's confirm dialog asks whether the player owns the
// full game, and Yes writes license_mask = 1 and restarts. Calls from the
// main menu and any other offer leave the game; the stub would come back and
// leave the game's own checkbox on screen.
REX_HOOK_RAW(__imp__XamShowMarketplaceUI) {
  constexpr rex::u32 kContentItem = 1;
  constexpr rex::u64 kFullGameOffer = 0x584108DB00000001ull;
  if (g_main_menu_action || ctx.r4.u32 != kContentItem || ctx.r5.u64 != kFullGameOffer) {
    rex::kernel::GetCurrent().GetTitleExit().ExitTitle(rex::kernel::TitleExitReason::kHardExit);
    return;
  }
  // REKEF_CONFIRM(text id, buttons, 0, 0) is the game's Yes/No dialog. It
  // returns once the player answers; 910 is Yes. Title Update 2 adds a fifth
  // argument, 0 here. The id string lives on the guest stack for that call.
  constexpr char kText[] = "STR_PURCHASE_TO_CONTINUE";
  constexpr rex::u32 kYes = 910;
  PPCContext saved = ctx;
  ctx.r1.u64 = (saved.r1.u32 - 256) & ~0xfu;
  const rex::u32 text = ctx.r1.u32 + 128;
  std::memcpy(base + text, kText, sizeof(kText));
  ctx.r3.u64 = text;
  ctx.r4.u64 = 1;
  ctx.r5.u64 = 0;
  ctx.r6.u64 = 0;
  ctx.r7.u64 = 0;
  REKEF_CONFIRM(ctx, base);
  const bool yes = ctx.r3.u32 == kYes;
  ctx = saved;
  ctx.r3.u64 = 0;
  if (yes && !g_restarting && SetRekefFullGame()) {
    g_restarting = true;
    rex::app::RequestRestart();
  }
}
