// rekef - ReXGlue Recompiled Project
//
// Apply a Title Update XEX patch to the base default.xex and write a plain
// XEX the rest of the build can use. The SDK only applies patches in memory;
// this turns the result into a normal executable.

#include <rex/filesystem/file_system_factory.h>
#include <rex/module.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

extern "C" rex::IInterface* ReXCreateInterface(const char* name, rex::u32 version);

namespace {

std::vector<std::uint8_t> ReadFile(const char* path) {
  std::ifstream in(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(in), {}};
}

std::uint32_t Get32(const std::vector<std::uint8_t>& b, std::size_t at) {
  return std::uint32_t(b[at]) << 24 | b[at + 1] << 16 | b[at + 2] << 8 | b[at + 3];
}

void Put32(std::vector<std::uint8_t>& b, std::size_t at, std::uint32_t v) {
  b[at] = static_cast<std::uint8_t>(v >> 24);
  b[at + 1] = static_cast<std::uint8_t>(v >> 16);
  b[at + 2] = static_cast<std::uint8_t>(v >> 8);
  b[at + 3] = static_cast<std::uint8_t>(v);
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 4) {
    std::cerr << "usage: rekef-apply-tu <base.xex> <patch.xexp> <out.xex>\n";
    return 2;
  }

  auto* factory = static_cast<rex::filesystem::IFileSystemFactory*>(ReXCreateInterface(
      rex::filesystem::IFileSystemFactory::kInterface.name,
      rex::filesystem::IFileSystemFactory::kInterface.version));
  if (factory == nullptr) {
    std::cerr << "rekef-apply-tu: filesystem module is missing.\n";
    return 1;
  }

  const auto base_file = ReadFile(argv[1]);
  const auto patch_file = ReadFile(argv[2]);
  auto base = factory->ParseXEX(base_file);
  auto patch = factory->ParseXEX(patch_file);
  if (!base) {
    std::cerr << "rekef-apply-tu: cannot read " << argv[1] << ": " << base.error().message << '\n';
    return 1;
  }
  if (!patch) {
    std::cerr << "rekef-apply-tu: cannot read " << argv[2] << ": " << patch.error().message << '\n';
    return 1;
  }
  if (!(*patch)->IsPatch()) {
    std::cerr << "rekef-apply-tu: " << argv[2] << " is not a title update patch.\n";
    return 1;
  }

  std::vector<std::uint8_t> image(16u << 20);
  if (auto r = (*base)->Decode(base_file, image); !r) {
    std::cerr << "rekef-apply-tu: decode failed: " << r.error().message << '\n';
    return 1;
  }
  auto patched = (*base)->ApplyHeaderDelta(**patch);
  if (!patched) {
    std::cerr << "rekef-apply-tu: header patch failed: " << patched.error().message << '\n';
    return 1;
  }
  if (auto r = (*patched)->ApplyImageDelta(**patch, image); !r) {
    std::cerr << "rekef-apply-tu: image patch failed: " << r.error().message << '\n';
    return 1;
  }
  image.resize((*patched)->GetImageSize());

  auto header_bytes = (*patched)->GetHeaderBytes();
  std::vector<std::uint8_t> header(header_bytes.begin(), header_bytes.end());
  const std::uint32_t flags = Get32(header, 4);
  const std::uint32_t header_size = Get32(header, 8);
  const std::uint32_t count = Get32(header, 0x14);
  // Clear patch module flags and store the image uncompressed/unencrypted so
  // the written file is a normal XEX, not a delta.
  Put32(header, 4, flags & ~0x70u);
  for (std::uint32_t i = 0; i < count; ++i) {
    const std::size_t e = 0x18 + 8 * i;
    if (Get32(header, e) != 0x3FF) {
      continue;
    }
    const std::uint32_t value = Get32(header, e + 4);
    Put32(header, value, 8);
    header[value + 4] = 0;
    header[value + 5] = 0;
    header[value + 6] = 0;
    header[value + 7] = 0;
  }
  if (header.size() < header_size) {
    header.resize(header_size);
  }

  std::ofstream out(argv[3], std::ios::binary);
  if (!out) {
    std::cerr << "rekef-apply-tu: cannot write " << argv[3] << '\n';
    return 1;
  }
  out.write(reinterpret_cast<const char*>(header.data()), header_size);
  out.write(reinterpret_cast<const char*>(image.data()), static_cast<std::streamsize>(image.size()));
  if (!out) {
    std::cerr << "rekef-apply-tu: write failed.\n";
    return 1;
  }
  std::cout << "Wrote " << argv[3] << " (" << header_size + image.size() << " bytes).\n";
  return 0;
}
