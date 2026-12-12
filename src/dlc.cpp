#include "dlc.h"

#include <algorithm>
#include <array>
#include <system_error>
#include <vector>

#include <rex/kernel/title_runtime.h>
#include <rex/logging/log_category.h>
#include <rex/xam/content_manager.h>

RekefSettings& GetRekefSettings() {
  static RekefSettings settings;
  return settings;
}

void SyncDlc(rex::kernel::TitleRuntime& title) {
  const std::filesystem::path root = GetRekefSettings().dlc_root.Get();
  if (root.empty()) {
    return;
  }
  auto& content = title.GetContentManager();
  using ContentId = std::array<rex::u8, 20>;

  // A folder that cannot be read must not look like "no DLC" and remove it all.
  std::vector<std::filesystem::path> packages;
  std::error_code error;
  std::filesystem::directory_iterator it(root, error);
  if (error) {
    REXLOG_WARN("rekef: DLC folder {} cannot be read, DLC left as it is", root.string());
    return;
  }
  for (const auto& entry : it) {
    if (entry.is_regular_file(error)) packages.push_back(entry.path());
  }
  std::sort(packages.begin(), packages.end());

  std::vector<ContentId> wanted;
  for (const auto& package : packages) {
    auto info = content.InspectPackage(package);
    if (!info || info->content_type != rex::kernel::XContentType::kMarketplaceContent) {
      REXLOG_WARN("rekef: {} is not a DLC package, skipped", package.string());
      continue;
    }
    wanted.push_back(info->content_id);
  }

  std::vector<ContentId> have;
  for (const auto& installed : content.ListInstalledPackages()) {
    if (installed.info.content_type != rex::kernel::XContentType::kMarketplaceContent) continue;
    if (std::find(wanted.begin(), wanted.end(), installed.info.content_id) != wanted.end()) {
      have.push_back(installed.info.content_id);
      continue;
    }
    if (auto removed = content.DeleteContent(installed.data.xuid, installed.data); !removed) {
      REXLOG_WARN("rekef: could not remove DLC {}: {}", installed.data.GetFileName(),
                  removed.error().message);
    } else {
      REXLOG_INFO("rekef: removed DLC {}", installed.data.GetFileName());
    }
  }

  for (const auto& package : packages) {
    auto info = content.InspectPackage(package);
    if (!info || info->content_type != rex::kernel::XContentType::kMarketplaceContent ||
        std::find(have.begin(), have.end(), info->content_id) != have.end()) {
      continue;
    }
    if (auto installed = content.InstallContent(package); !installed) {
      REXLOG_WARN("rekef: could not install DLC {}: {}", package.string(), installed.error().message);
    } else {
      REXLOG_INFO("rekef: installed DLC {}", installed->GetFileName());
      have.push_back(info->content_id);
    }
  }
}
