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

#include "settings_menu.h"

extern "C" void __imp__sub_821A0678(PPCContext& ctx, u8* base);
extern "C" void __imp__sub_821A3060(PPCContext& ctx, u8* base);
extern "C" void __imp__sub_8219DC98(PPCContext& ctx, u8* base);
extern "C" void __imp__sub_8219DAF8(PPCContext& ctx, u8* base);

// Main menu, full game: the stock code scans for DLC (sub_82103DB8), then
// relabels the extc button to Download Content and enables it. Its action ends
// in the marketplace, so the button is switched off after the stock code runs.
// Leaderboards and Achievements need Xbox Live and are switched off too.
// scr_main.slb puts all three below Quit.
REX_HOOK_RAW(sub_8219DAF8) {
  const rex::u32 screen = ctx.r3.u32;
  __imp__sub_8219DAF8(ctx, base);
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
// the same way as Unlock. sub_820F74F0 does nothing for a button that is no
// longer in the list.
REX_HOOK_RAW(sub_821A3060) {
  const rex::u32 screen = ctx.r3.u32;
  __imp__sub_821A3060(ctx, base);
  PPCContext saved = ctx;
  for (const rex::u32 name : {0x6c656164u /* lead */, 0x61636865u /* ache */}) {
    ctx.r3.u64 = screen;
    ctx.r4.u64 = name;
    REX_CALL_INDIRECT_FUNC(REX_LOAD_U32(REX_LOAD_U32(screen) + 440));
    if (ctx.r3.u32 != 0) {
      ctx.r4.u64 = ctx.r3.u64;
      ctx.r3.u64 = REX_LOAD_U32(screen + 10504);
      sub_820F74F0(ctx, base);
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
  sub_823F8538(ctx, base);
  const rex::u32 screen = ctx.r3.u32;
  if (screen == 0) {
    ctx = saved;
    return;
  }
  ctx.r3.u64 = screen;
  ctx.r4.s64 = 0;
  sub_821A0220(ctx, base);

  constexpr rex::u32 kRootSlot = 0x82483AC0;
  constexpr rex::u32 kScriptPath = 0x8206E2B0;
  // The id the stock DLC screen used here. 38 belongs to another screen.
  constexpr rex::u32 kScreenId = 35;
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
REX_HOOK_RAW(sub_821A0678) {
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
  __imp__sub_821A0678(ctx, base);
}

// Main-menu actions. Quit (formerly Return to Arcade) reaches the
// marketplace from here and has to leave the game.
REX_HOOK_RAW(sub_8219DC98) {
  g_main_menu_action = true;
  __imp__sub_8219DC98(ctx, base);
  g_main_menu_action = false;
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
  // sub_82191A30(text id, buttons, 0, 0) is the game's Yes/No dialog. It
  // returns once the player answers; 910 is Yes. The id string lives on the
  // guest stack for that call.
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
  sub_82191A30(ctx, base);
  const bool yes = ctx.r3.u32 == kYes;
  ctx = saved;
  ctx.r3.u64 = 0;
  if (yes && !g_restarting && SetRekefFullGame()) {
    g_restarting = true;
    rex::app::RequestRestart();
  }
}
