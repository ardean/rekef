#pragma once

#include <filesystem>

#include <rex/setting.h>

namespace rex::kernel {
class TitleRuntime;
}

class RekefSettings final : public rex::SettingOwner {
 public:
  RekefSettings() : SettingOwner("rekef") {}

  REX_SETTING(std::filesystem::path, dlc_root, "",
              "Folder of DLC packages. Each start installs the new ones and removes the installed "
              "DLC that is no longer in it. Empty leaves DLC alone",
              rex::kInitOnly);
};

RekefSettings& GetRekefSettings();

// Makes the installed DLC match rekef.dlc_root. A bad package is logged and skipped.
void SyncDlc(rex::kernel::TitleRuntime& title);
