#include "settings_menu.h"

#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iterator>

#include <rex/hid/input_system.h>
#include <rex/module.h>
#include <rex/settings_registry.h>
#include <rex/ui/ui_system.h>

namespace {

std::uint32_t CurrentU32(const char* name, std::uint32_t fallback) {
  const auto setting = REX_SETTINGS().Find(name);
  if (!setting) {
    return fallback;
  }
  return static_cast<std::uint32_t>(std::strtoul(setting.value()->GetText().c_str(), nullptr, 10));
}

bool WriteConfig(std::uint32_t language, std::uint32_t license_mask, bool fullscreen, bool vibration) {
  const auto path = RekefConfigPath();
  if (path.empty()) {
    return false;
  }
  std::error_code error;
  std::filesystem::create_directories(path.parent_path(), error);
  std::ofstream out(path);
  if (!out) {
    return false;
  }
  out << "# Help & Options, the language row, then a language in the dropdown. It applies on the next start.\n"
         "# 1 English, 2 Japanese, 3 German, 4 French, 5 Spanish, 6 Italian, 7 Korean, 8 Chinese\n"
         "\n"
         "[kernel]\n"
         "user_language = "
      << language
      << "\n"
         "# 0 trial. Set 1 only if you bought the full game on Xbox Live.\n"
         "license_mask = "
      << license_mask
      << "\n"
         "\n"
         "[ui]\n"
         "fullscreen = "
      << (fullscreen ? "true" : "false")
      << "\n"
         "\n"
         "[hid]\n"
         "vibration = "
      << (vibration ? "true" : "false") << "\n";
  return static_cast<bool>(out);
}

}  // namespace

std::filesystem::path RekefConfigPath() {
  const char* home = std::getenv("HOME");
  if (home == nullptr || home[0] == '\0') {
    return {};
  }
  return std::filesystem::path(home) / ".config/rekef/rekef.toml";
}

namespace {

bool WriteWithCurrent(std::uint32_t language, std::uint32_t license_mask) {
  bool fullscreen = true;
  bool vibration = true;
  if (auto* ui = REX_INTERFACE(rex::ui::IUISystem)) {
    fullscreen = ui->GetSettings().fullscreen.Get();
  }
  if (auto* input = REX_INTERFACE(rex::hid::IInputSystem)) {
    vibration = input->GetSettings().vibration.Get();
  }
  return WriteConfig(language, license_mask, fullscreen, vibration);
}

}  // namespace

bool SetRekefLanguage(std::uint32_t language) {
  return WriteWithCurrent(language, CurrentU32("kernel.license_mask", 0));
}

bool SetRekefFullGame() {
  return WriteWithCurrent(CurrentU32("kernel.user_language", 1), 1);
}
