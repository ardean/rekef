// rekef-patch: builds the patched menu files from the stock game files.
//
//   rekef-patch <assets>
//
// The first run copies the stock Full_Init.blk and Full_Game.blk.bz2 into
// <assets>/.stock/ (after checking their MD5 against the XBLA package). Every
// run rebuilds both files from those copies, so it can run again at any time.
// Formats: docs/blockfiles.md, docs/menu.md, docs/language.md.

#include <bzlib.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace fs = std::filesystem;
using Bytes = std::vector<std::uint8_t>;

namespace {

[[noreturn]] void Fail(const std::string& message) { throw std::runtime_error(message); }

void Check(bool ok, const std::string& message) {
  if (!ok) Fail(message);
}

Bytes ReadFile(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  Check(bool(in), "cannot read " + path.string());
  return Bytes(std::istreambuf_iterator<char>(in), {});
}

void WriteFile(const fs::path& path, const Bytes& data) {
  fs::path temp = path;
  temp += ".tmp";
  {
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    Check(bool(out), "cannot write " + temp.string());
    out.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
    Check(bool(out), "cannot write " + temp.string());
  }
  fs::rename(temp, path);
}

std::uint32_t Get32(const Bytes& b, std::size_t at) {
  Check(at + 4 <= b.size(), "read past the end");
  return std::uint32_t(b[at]) << 24 | std::uint32_t(b[at + 1]) << 16 | std::uint32_t(b[at + 2]) << 8 | b[at + 3];
}

void Put32(Bytes& b, std::size_t at, std::uint32_t v) {
  b[at] = std::uint8_t(v >> 24);
  b[at + 1] = std::uint8_t(v >> 16);
  b[at + 2] = std::uint8_t(v >> 8);
  b[at + 3] = std::uint8_t(v);
}

void Put16(Bytes& b, std::size_t at, std::uint16_t v) {
  b[at] = std::uint8_t(v >> 8);
  b[at + 1] = std::uint8_t(v);
}

std::uint32_t GetLE32(const Bytes& b, std::size_t at) {
  Check(at + 4 <= b.size(), "read past the end");
  return b[at] | std::uint32_t(b[at + 1]) << 8 | std::uint32_t(b[at + 2]) << 16 | std::uint32_t(b[at + 3]) << 24;
}

void AppendLE32(Bytes& b, std::uint32_t v) {
  for (int i = 0; i < 4; ++i) b.push_back(std::uint8_t(v >> (8 * i)));
}

bool Equal(const Bytes& b, std::size_t at, std::string_view s) {
  return at + s.size() <= b.size() && std::memcmp(b.data() + at, s.data(), s.size()) == 0;
}

// ---- MD5 (RFC 1321) ----

std::array<std::uint8_t, 16> Md5(const std::uint8_t* data, std::size_t size) {
  static constexpr std::uint32_t k[64] = {
      0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
      0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
      0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
      0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
      0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
      0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
      0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
      0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391};
  static constexpr int r[64] = {7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
                                5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20,
                                4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
                                6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21};
  Bytes msg(data, data + size);
  msg.push_back(0x80);
  while (msg.size() % 64 != 56) msg.push_back(0);
  const std::uint64_t bits = std::uint64_t(size) * 8;
  for (int i = 0; i < 8; ++i) msg.push_back(std::uint8_t(bits >> (8 * i)));
  std::uint32_t h[4] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476};
  for (std::size_t chunk = 0; chunk < msg.size(); chunk += 64) {
    std::uint32_t w[16];
    for (int i = 0; i < 16; ++i) w[i] = GetLE32(msg, chunk + 4 * i);
    std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
    for (int i = 0; i < 64; ++i) {
      std::uint32_t f;
      int g;
      if (i < 16) {
        f = (b & c) | (~b & d);
        g = i;
      } else if (i < 32) {
        f = (d & b) | (~d & c);
        g = (5 * i + 1) % 16;
      } else if (i < 48) {
        f = b ^ c ^ d;
        g = (3 * i + 5) % 16;
      } else {
        f = c ^ (b | ~d);
        g = (7 * i) % 16;
      }
      const std::uint32_t t = d;
      d = c;
      c = b;
      const std::uint32_t x = a + f + k[i] + w[g];
      b = b + (x << r[i] | x >> (32 - r[i]));
      a = t;
    }
    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
  }
  std::array<std::uint8_t, 16> out{};
  for (int i = 0; i < 16; ++i) out[i] = std::uint8_t(h[i / 4] >> (8 * (i % 4)));
  return out;
}

std::string Hex(const std::array<std::uint8_t, 16>& digest) {
  static constexpr char digits[] = "0123456789abcdef";
  std::string s;
  for (auto byte : digest) {
    s += digits[byte >> 4];
    s += digits[byte & 15];
  }
  return s;
}

std::string Md5Hex(const Bytes& b) { return Hex(Md5(b.data(), b.size())); }

// ---- chunked bzip2 (kind 6) ----

constexpr std::uint32_t kChunk = 5921829;

Bytes Unpack(const Bytes& packed) {
  Check(GetLE32(packed, 0) == 6, "not a chunked bzip2 block file");
  const std::uint32_t total = GetLE32(packed, 4);
  Bytes out;
  out.reserve(total);
  std::size_t at = 8;
  while (out.size() < total) {
    const std::uint32_t usize = GetLE32(packed, at);
    const std::uint32_t csize = GetLE32(packed, at + 4);
    at += 8;
    Check(at + csize <= packed.size(), "truncated bzip2 chunk");
    const std::size_t start = out.size();
    out.resize(start + usize);
    unsigned int got = usize;
    const int rc = BZ2_bzBuffToBuffDecompress(reinterpret_cast<char*>(out.data() + start), &got,
                                              const_cast<char*>(reinterpret_cast<const char*>(packed.data() + at)),
                                              csize, 0, 0);
    Check(rc == BZ_OK && got == usize, "bzip2 chunk does not decompress");
    at += csize;
  }
  Check(out.size() == total, "block size does not match its header");
  return out;
}

Bytes Pack(const Bytes& raw) {
  Bytes out;
  AppendLE32(out, 6);
  AppendLE32(out, std::uint32_t(raw.size()));
  for (std::size_t at = 0; at < raw.size(); at += kChunk) {
    const std::uint32_t usize = std::uint32_t(std::min<std::size_t>(kChunk, raw.size() - at));
    Bytes comp(usize + usize / 100 + 600);
    unsigned int csize = std::uint32_t(comp.size());
    const int rc = BZ2_bzBuffToBuffCompress(reinterpret_cast<char*>(comp.data()), &csize,
                                            const_cast<char*>(reinterpret_cast<const char*>(raw.data() + at)), usize,
                                            9, 0, 0);
    Check(rc == BZ_OK, "bzip2 compression failed");
    AppendLE32(out, usize);
    AppendLE32(out, csize);
    out.insert(out.end(), comp.begin(), comp.begin() + csize);
  }
  return out;
}

// ---- block file directory ----

struct Entry {
  std::size_t at;  // directory slot
  std::string name;
  std::uint32_t offset;
  std::uint32_t size;
};

std::vector<Entry> Directory(const Bytes& block) {
  std::vector<Entry> entries;
  for (std::size_t at = 0x20; at + 0x60 <= block.size() && block[at] != 0; at += 0x60) {
    const char* name = reinterpret_cast<const char*>(block.data() + at);
    entries.push_back({at, std::string(name, strnlen(name, 64)), Get32(block, at + 68), Get32(block, at + 72)});
  }
  Check(!entries.empty(), "block file has no directory");
  return entries;
}

Entry Find(const Bytes& block, std::string_view name) {
  for (const Entry& e : Directory(block)) {
    if (e.name == name) return e;
  }
  Fail("block file has no " + std::string(name));
}

Bytes Extract(const Bytes& block, const Entry& e) {
  Check(std::size_t(e.offset) + e.size <= block.size(), e.name + " runs past the block");
  Bytes data(block.begin() + e.offset, block.begin() + e.offset + e.size);
  const auto digest = Md5(data.data(), data.size());
  Check(std::memcmp(digest.data(), block.data() + e.at + 80, 16) == 0, e.name + " does not match its MD5");
  return data;
}

void SetHash(Bytes& block, const Entry& e) {
  const auto digest = Md5(block.data() + e.offset, e.size);
  std::memcpy(block.data() + e.at + 80, digest.data(), 16);
}

// Same size: write in place.
void Overwrite(Bytes& block, const Entry& e, const Bytes& data) {
  Check(data.size() == e.size, e.name + " changed size");
  std::copy(data.begin(), data.end(), block.begin() + e.offset);
  SetHash(block, e);
}

// Any size: the next file stays 32-byte aligned and every later file moves.
void Replace(Bytes& block, const Entry& e, const Bytes& data) {
  std::uint32_t next = std::uint32_t(block.size());
  for (const Entry& other : Directory(block)) {
    if (other.offset > e.offset) next = std::min(next, other.offset);
  }
  Check(next % 0x20 == 0, e.name + " is not followed by an aligned file");
  const std::uint32_t new_next = (e.offset + std::uint32_t(data.size()) + 0x1f) & ~0x1fu;
  const std::int64_t growth = std::int64_t(new_next) - next;
  Bytes region(data);
  region.resize(new_next - e.offset, 0);
  block.erase(block.begin() + e.offset, block.begin() + next);
  block.insert(block.begin() + e.offset, region.begin(), region.end());
  for (const Entry& other : Directory(block)) {
    if (other.offset > e.offset) Put32(block, other.at + 68, std::uint32_t(other.offset + growth));
  }
  Put32(block, e.at + 72, std::uint32_t(data.size()));
  SetHash(block, Entry{e.at, e.name, e.offset, std::uint32_t(data.size())});
}

// ---- general/code_strings.bst ----
//
// u16 1, u16 3, u32 strings, u32 slots, u32 columns, then the column codes
// (XX EN SP FR GE IT CH JP KR), then one u32 offset per slot. Each string id is
// followed by its 8 language slots. A slot is UTF-16BE up to a NUL; a new text
// has to fit in front of the next slot.

constexpr int kColumns = 9;  // id + 8 languages

struct Text {
  const char* id;
  // EN, SP, FR, GE, IT, CH (Traditional), JP, KR. nullptr keeps the stock text.
  std::array<const char*, 8> slots;
};

// Dead ids (no reference in the XEX or a script) are reused for the language
// dropdown and the unlock question. docs/language.md and docs/menu.md list them.
// The Chinese, Japanese, and Korean fonts may not have the glyphs for a new
// sentence, so those slots stay English.
constexpr Text kTexts[] = {
    {"STR_PURCHASE_TO_CONTINUE",
     {"Did you buy the full game on Xbox Live?\nChoose Yes only if you own it. The game restarts.",
      "¿Compraste el juego completo en Xbox Live?\nElige Sí solo si es tuyo. El juego se reinicia.",
      "Avez-vous acheté le jeu complet sur Xbox Live ?\nOui seulement si c'est le cas. Le jeu redémarre.",
      "Hast du die Vollversion auf Xbox Live gekauft?\nWähle Ja nur, wenn sie dir gehört. Das Spiel startet neu.",
      "Hai acquistato il gioco completo su Xbox Live?\nScegli Sì solo se è tuo. Il gioco si riavvia.",
      "Own full game? Yes unlocks.", "Own the full game? Yes restarts unlocked.",
      "Did you buy the full game? Yes restarts it unlocked."}},
    {"STR_EXIT_TO_ARCADE", {"Quit", "Salir", "Quitter", "Beenden", "Esci", nullptr, nullptr, nullptr}},
    {"STR_OPT_DLC", {"Language", "Idioma", "Langue", "Sprache", "Lingua", "語言", "言語", "언어"}},
    // The options script labels the sound row with this id. The stock string
    // table never had it, so the row drew the raw id.
    {"STR_OPT_SOUND", {"Sound", "Sonido", "Son", "Ton", "Suono", "音效", "サウンド", "사운드"}},
    {"STR_SURE_QUIT", {"Language", "Idioma", "Langue", "Sprache", "Lingua", "語言", "言語", "언어"}},
    {"STR_SCROLL_UP_DOWN", {"English", "English", "English", "English", "English", "English", "English", "English"}},
    {"STR_COULDNT_OPEN", {"Deutsch", "Deutsch", "Deutsch", "Deutsch", "Deutsch", "Deutsch", "Deutsch", "Deutsch"}},
    {"STR_COULDNT_READ",
     {"Français", "Français", "Français", "Français", "Français", "Français", "Français", "Français"}},
    {"STR_CANCELING", {"Español", "Español", "Español", "Español", "Español", "Español", "Español", "Español"}},
    {"STR_LOAD_GAME_COL1",
     {"Italiano", "Italiano", "Italiano", "Italiano", "Italiano", "Italiano", "Italiano", "Italiano"}},
    {"STR_TECH_LEVEL", {"Japanese", "Japanese", "Japanese", "Japanese", "Japanese", "Japanese", "日本語", "Japanese"}},
    {"STR_JOIN_GAME_COL1", {"Korean", "Korean", "Korean", "Korean", "Korean", "Korean", "Korean", "한국어"}},
    {"STR_WORKSHOP_TITLE", {"Chinese", "Chinese", "Chinese", "Chinese", "Chinese", "中文", "Chinese", "Chinese"}},
};

std::u16string Utf16(std::string_view s) {
  std::u16string out;
  for (std::size_t i = 0; i < s.size();) {
    const unsigned char c = s[i];
    char32_t cp;
    int n;
    if (c < 0x80) {
      cp = c;
      n = 1;
    } else if ((c >> 5) == 6) {
      cp = c & 0x1f;
      n = 2;
    } else if ((c >> 4) == 14) {
      cp = c & 0x0f;
      n = 3;
    } else {
      Fail("text outside the BMP");
    }
    Check(i + n <= s.size(), "bad UTF-8");
    for (int k = 1; k < n; ++k) cp = cp << 6 | (s[i + k] & 0x3f);
    out += char16_t(cp);
    i += n;
  }
  return out;
}

// The sound row's id is not in the stock table. Append one row: nine new
// offsets, and every old offset moves by those 36 bytes.
Bytes EnsureString(Bytes bst, const Text& text) {
  Check(Get32(bst, 0) == 0x00010003, "code_strings.bst header changed");
  const std::uint32_t strings = Get32(bst, 4);
  const std::uint32_t slots = Get32(bst, 8);
  Check(Get32(bst, 12) == kColumns && slots == strings * kColumns, "code_strings.bst layout changed");
  constexpr std::size_t kTable = 0x24;
  const std::u16string id = Utf16(text.id);
  for (std::uint32_t r = 0; r < strings; ++r) {
    const std::uint32_t at = Get32(bst, kTable + 4 * r * kColumns);
    std::u16string got;
    for (std::uint32_t i = at;; i += 2) {
      const char16_t c = char16_t(bst[i] << 8 | bst[i + 1]);
      if (c == 0) break;
      got += c;
    }
    if (got == id) return bst;
  }

  const std::uint32_t shift = 4 * kColumns;
  Bytes out(bst.size() + shift);
  std::copy(bst.begin(), bst.begin() + kTable, out.begin());
  Put32(out, 4, strings + 1);
  Put32(out, 8, slots + kColumns);
  for (std::uint32_t i = 0; i < slots; ++i) Put32(out, kTable + 4 * i, Get32(bst, kTable + 4 * i) + shift);
  std::copy(bst.begin() + kTable + 4 * slots, bst.end(), out.begin() + kTable + 4 * slots + shift);

  std::uint32_t at = std::uint32_t(out.size());
  std::vector<std::u16string> values;
  values.push_back(id);
  for (const char* slot : text.slots) values.push_back(Utf16(slot ? slot : ""));
  Check(values.size() == kColumns, "string row is short");
  for (std::uint32_t c = 0; c < kColumns; ++c) {
    Put32(out, kTable + 4 * (slots + c), at);
    for (char16_t ch : values[c]) {
      out.push_back(std::uint8_t(ch >> 8));
      out.push_back(std::uint8_t(ch));
      at += 2;
    }
    out.push_back(0);
    out.push_back(0);
    at += 2;
  }
  return out;
}

void PatchStrings(Bytes& bst) {
  Check(Get32(bst, 0) == 0x00010003, "code_strings.bst header changed");
  const std::uint32_t strings = Get32(bst, 4);
  const std::uint32_t slots = Get32(bst, 8);
  Check(Get32(bst, 12) == kColumns && slots == strings * kColumns, "code_strings.bst layout changed");
  Check(Equal(bst, 0x10, "XXENSPFRGEITCHJPKR"), "code_strings.bst columns changed");
  constexpr std::size_t kTable = 0x24;
  std::vector<std::uint32_t> offsets(slots);
  for (std::uint32_t i = 0; i < slots; ++i) offsets[i] = Get32(bst, kTable + 4 * i);
  Check(offsets[0] == kTable + 4 * slots, "code_strings.bst table does not end at the first string");
  std::vector<std::uint32_t> starts(offsets);
  std::sort(starts.begin(), starts.end());
  Check(std::adjacent_find(starts.begin(), starts.end()) == starts.end(), "code_strings.bst shares a slot");

  auto read = [&](std::uint32_t at) {
    std::u16string s;
    for (;; at += 2) {
      Check(at + 2 <= bst.size(), "string runs past code_strings.bst");
      const char16_t c = char16_t(bst[at] << 8 | bst[at + 1]);
      if (c == 0) return s;
      s += c;
    }
  };
  auto room = [&](std::uint32_t at) {
    const auto next = std::upper_bound(starts.begin(), starts.end(), at);
    return (next == starts.end() ? std::uint32_t(bst.size()) : *next) - at;
  };

  for (const Text& text : kTexts) {
    const std::u16string id = Utf16(text.id);
    std::uint32_t row = strings;
    for (std::uint32_t r = 0; r < strings; ++r) {
      if (read(offsets[r * kColumns]) == id) row = r;
    }
    Check(row != strings, std::string("code_strings.bst has no ") + text.id);
    for (int c = 0; c < 8; ++c) {
      if (!text.slots[c]) continue;
      const std::uint32_t slot = row * kColumns + 1 + c;
      const std::uint32_t at = offsets[slot];
      // The same text earlier in the row: point this slot at it.
      const char* const* same = std::find_if(text.slots.begin(), text.slots.begin() + c, [&](const char* s) {
        return s && std::strcmp(s, text.slots[c]) == 0;
      });
      if (same != text.slots.begin() + c) {
        Put32(bst, kTable + 4 * slot, offsets[row * kColumns + 1 + (same - text.slots.begin())]);
        continue;
      }
      const std::u16string value = Utf16(text.slots[c]);
      const std::uint32_t need = std::uint32_t(value.size() + 1) * 2;
      Check(need <= room(at), std::string(text.id) + ": " + text.slots[c] + " does not fit");
      std::fill(bst.begin() + at, bst.begin() + at + room(at), 0);
      for (std::size_t k = 0; k < value.size(); ++k) Put16(bst, at + 2 * k, value[k]);
    }
  }
}

// ---- gui/front_end/scr_DLC_options.slb, the language dropdown ----
//
// Built from the stock scr_options.slb (Help & Options): same widgets and
// highlight, eight buttons, a narrower panel. Layout: docs/blockfiles.md.

struct Row {
  const char* tag;     // read by src/rekef_hooks.cpp
  const char* widget;  // widget name, also the name table entry
  const char* label;   // string id from kTexts
};

// Not "sond": Help & Options removes that widget while a game is running, so
// Español would vanish from the in-game language dropdown.
constexpr Row kRows[] = {
    {"ENGL", "htop", "STR_SCROLL_UP_DOWN"}, {"DEUT", "cont", "STR_COULDNT_OPEN"},
    {"FRAN", "audi", "STR_COULDNT_READ"},   {"SPAN", "span", "STR_CANCELING"},
    {"ITAL", "dlct", "STR_LOAD_GAME_COL1"}, {"JAPN", "cred", "STR_TECH_LEVEL"},
    {"KORE", "kore", "STR_JOIN_GAME_COL1"}, {"CHIN", "chin", "STR_WORKSHOP_TITLE"},
};

Bytes BuildLanguageScript(const Bytes& o) {
  // Stock scr_options.slb offsets.
  constexpr std::size_t kPool = 0x6c, kNames = 0x1b0, kRecords = 0x390, kButtons = 0x72c, kCred = 0x9c0,
                        kHelp = 0xa44, kEnd = 0xac8, kButton = 0x84, kNameEntry = 0x50;
  Check(o.size() == 0xb6c && Equal(o, kNames, "htop") && Equal(o, kRecords + 4, "sCon") &&
            Equal(o, kButtons, "WBBthtop") && Equal(o, kCred, "WBBtcred") && Equal(o, kHelp, "WHtB") &&
            Get32(o, 0x18) == 6 && Get32(o, 0x20) == 14,
        "scr_options.slb is not the stock script");

  Bytes out(o.begin(), o.begin() + kPool);  // header and the two bubble paths
  auto put = [&](std::string_view s) {
    const std::uint32_t at = std::uint32_t(out.size());
    out.insert(out.end(), s.begin(), s.end());
    out.push_back(0);
    return at;
  };
  const std::uint32_t title = put("STR_SURE_QUIT");
  std::vector<std::pair<std::uint32_t, std::uint32_t>> labels;
  for (const Row& row : kRows) {
    const std::uint32_t label = put(row.label);
    labels.emplace_back(label, put("gui/general/buttons/button.spa"));
  }
  const std::uint32_t help = put("gui/general/help_bar.spa");
  const std::uint32_t none = put("NONE");
  while (out.size() % 16) out.push_back(0);

  const std::uint32_t names = std::uint32_t(out.size());
  for (const Row& row : kRows) {
    out.insert(out.end(), row.widget, row.widget + 4);
    out.insert(out.end(), o.begin() + kNames + 4, o.begin() + kNames + kNameEntry);
  }

  const std::uint32_t records = std::uint32_t(out.size());
  const std::int64_t shift = std::int64_t(records) - kRecords;
  out.insert(out.end(), o.begin() + kRecords, o.begin() + kHelp);
  for (int i = 0; i < 2; ++i) out.insert(out.end(), o.begin() + kCred, o.begin() + kHelp);
  out.insert(out.end(), o.begin() + kHelp, o.begin() + kEnd);
  auto moved = [&](std::size_t r) { return std::uint32_t(r + shift + (r < kHelp ? 0 : 2 * kButton)); };

  std::vector<std::pair<std::uint32_t, std::uint32_t>> pairs = {
      {moved(0x4d8), 0x28}, {moved(0x5e0), 0x4a}, {moved(0x664), title}};
  for (std::size_t i = 0; i < std::size(kRows); ++i) {
    const std::size_t r = moved(kButtons) + i * kButton;
    Check(Equal(out, r, "WBBt"), "button record misplaced");
    std::memcpy(out.data() + r + 4, kRows[i].widget, 4);
    Put16(out, r + 0x18, 0x32);
    Put16(out, r + 0x1a, std::uint16_t(5 + 9 * i));
    Put16(out, r + 0x1c, 0x180);
    Put16(out, r + 0x1e, 0x36);
    std::memcpy(out.data() + r + 0x50, kRows[i].tag, 4);
    pairs.emplace_back(std::uint32_t(r + 0x40), labels[i].first);
    pairs.emplace_back(std::uint32_t(r + 0x44), labels[i].second);
  }
  pairs.emplace_back(moved(0xa84), help);
  pairs.emplace_back(moved(0xa88), none);
  for (auto [loc, value] : pairs) Put32(out, loc, value);

  const std::size_t panel = moved(0x418);
  Check(Equal(out, panel, "mCon") && Get32(out, panel + 0x18) == 0x03c002d0, "panel record misplaced");
  Put16(out, panel + 0x18, 500);

  Put32(out, 0x18, std::uint32_t(std::size(kRows)));
  Put32(out, 0x20, 16);
  pairs.emplace_back(0x1c, names);
  pairs.emplace_back(0x24, records);
  for (auto [loc, value] : pairs) {
    out.resize(out.size() + 8);
    Put32(out, out.size() - 8, loc);
    Put32(out, out.size() - 4, value);
  }
  out.resize(out.size() + 12);
  Put32(out, out.size() - 12, 0);
  Put16(out, out.size() - 8, std::uint16_t(pairs.size()));
  Put16(out, out.size() - 6, 2);
  Put32(out, out.size() - 4, 0x00c0ffee);
  return out;
}

// ---- gui/front_end/scr_main.slb ----
//
// Leaderboards (lead), Achievements (achi) and Download Content (extc) move
// below Quit at 1x1 so they are not drawn; src/rekef_hooks.cpp turns their
// input off. Help & Options and Quit move up under Multiplayer.

void PatchMainMenu(Bytes& s) {
  struct Move {
    std::size_t record;
    const char* widget;
    std::uint16_t y;
    bool hide;
  };
  constexpr Move kMoves[] = {{0x87c, "WBBtlead", 0x18f, true}, {0x900, "WBBtachi", 0x18f, true},
                             {0x984, "WBBtextc", 0x18f, true}, {0xa08, "WBBtopti", 0x8f, false},
                             {0xa8c, "WBBtexbt", 0xcf, false}};
  constexpr std::uint16_t kStockY[] = {0x8f, 0xcf, 0x10f, 0x14f, 0x18f};
  Check(s.size() == 0xc80, "scr_main.slb is not the stock script");
  for (std::size_t i = 0; i < std::size(kMoves); ++i) {
    const Move& m = kMoves[i];
    Check(Equal(s, m.record, m.widget) && Get32(s, m.record + 0x18) == (0x00230000u | kStockY[i]) &&
              Get32(s, m.record + 0x1c) == 0x01680040,
          "scr_main.slb is not the stock script");
    Put16(s, m.record + 0x1a, m.y);
    if (m.hide) {
      Put16(s, m.record + 0x1c, 1);
      Put16(s, m.record + 0x1e, 1);
    }
  }
}

// ---- stock files ----

struct Stock {
  const char* path;  // under assets/
  const char* md5;   // A Kingdom for Keflings XBLA, content 80EB5221...
};

constexpr Stock kInit = {"fsxb2/blockfiles/Full_Init.blk", "18cbe7e491c1873c6e8cd3e258364dfe"};
constexpr Stock kGame = {"fsxb2/blockfiles/Full_Game.blk.bz2", "76368c4519c4c43618df87a140b24ef2"};

Bytes LoadStock(const fs::path& assets, const Stock& stock) {
  const fs::path saved = assets / ".stock" / stock.path;
  const fs::path live = assets / stock.path;
  if (fs::exists(saved)) {
    Bytes data = ReadFile(saved);
    Check(Md5Hex(data) == stock.md5, saved.string() + " is not the stock file. Delete it and extract the package again.");
    return data;
  }
  Bytes data = ReadFile(live);
  Check(Md5Hex(data) == stock.md5,
        live.string() + " is not the stock file and there is no copy in .stock/. Extract the package again.");
  fs::create_directories(saved.parent_path());
  WriteFile(saved, data);
  return data;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) {
    std::fprintf(stderr, "usage: rekef-patch <assets>\n");
    return 2;
  }
  try {
    const fs::path assets = argv[1];
    Check(fs::is_regular_file(assets / "default.xex"), (assets / "default.xex").string() + " is missing");

    Bytes init = LoadStock(assets, kInit);
    const Entry bst = Find(init, "general/code_strings.bst");
    Bytes strings = Extract(init, bst);
    for (const Text& text : kTexts) strings = EnsureString(strings, text);
    PatchStrings(strings);
    Replace(init, bst, strings);

    Bytes game = Unpack(LoadStock(assets, kGame));
    const Entry options = Find(game, "gui/front_end/scr_options.slb");
    const Entry main_menu = Find(game, "gui/front_end/scr_main.slb");
    Bytes menu = Extract(game, main_menu);
    PatchMainMenu(menu);
    Overwrite(game, main_menu, menu);
    const Bytes language = BuildLanguageScript(Extract(game, options));
    Replace(game, Find(game, "gui/front_end/scr_DLC_options.slb"), language);

    WriteFile(assets / kInit.path, init);
    WriteFile(assets / kGame.path, Pack(game));
    std::printf("Patched %s and %s.\n", kInit.path, kGame.path);
    return 0;
  } catch (const std::exception& e) {
    std::fprintf(stderr, "rekef-patch: %s\n", e.what());
    return 1;
  }
}
