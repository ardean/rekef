// rekef - ReXGlue Recompiled Project

#include <expected>
#include <filesystem>

#include <rex/app/title_app.h>
#include <rex/path_settings.h>
#include <rex/settings_registry.h>

#include "dlc.h"
#include "generated/default/rekef_init.h"
#include "settings_menu.h"

class RekefApp : public rex::app::TitleApp {
 public:
  RekefApp() : TitleApp("rekef", kPPCImageConfig) {}

 protected:
  // English stays the default. ~/.config/rekef/rekef.toml holds per-user overrides.
  rex::Result<void> OnConfigure(rex::SettingsRegistry& settings) override {
    if (auto registered = settings.Register(GetRekefSettings()); !registered) {
      return registered;
    }
    const auto local = RekefConfigPath();
    if (local.empty()) {
      return rex::Ok();
    }
    if (auto title = settings.SetText(rex::SettingLayer::kTitle, "ui.title", "A Kingdom for Keflings");
        !title) {
      return title;
    }
    if (auto path = rex::GetPathSettings().config_file.Set(local); !path) {
      return std::unexpected(path.error());
    }
    std::error_code error;
    if (!std::filesystem::is_regular_file(local, error)) {
      return rex::Ok();
    }
    return settings.Load(local, rex::SettingLayer::kFile);
  }

  rex::Result<void> OnTitleLaunch(rex::kernel::TitleRuntime& title) override {
    SyncDlc(title);
    return TitleApp::OnTitleLaunch(title);
  }

  // Closing the game would otherwise ask Restart or Exit.
  // A restart from the language dropdown also ends the title; shutting down here would cancel it.
  void OnTitleExit(rex::kernel::TitleExitReason) override {
    if (!rex::app::IsShutdownRequested()) RequestShutdown();
  }
};

REX_TITLE_APP(RekefApp)
