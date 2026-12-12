#pragma once

#include <cstdint>
#include <filesystem>

/** ~/.config/rekef/rekef.toml, or empty when HOME is unset. */
[[nodiscard]] std::filesystem::path RekefConfigPath();

/**
 * Writes `language` into the config file. Returns false when the file cannot be written.
 */
bool SetRekefLanguage(std::uint32_t language);

/**
 * Writes `license_mask = 1` (the full game) into the config file and keeps the language.
 * Returns false when the file cannot be written.
 */
bool SetRekefFullGame();
