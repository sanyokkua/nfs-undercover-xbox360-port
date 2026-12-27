// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
// What this game draws with, read from the player's own files for gpu/prepare.h. Three libraries name everything: the effects with their
// techniques and passes, the vertices of each effect, and the shaders. How: docs/PORTING-undercover.md, "Graphics made ready ahead".
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>

#include "gpu/prepare.h"
#include "x360.h"

namespace
{
constexpr uint32_t NO_BLENDING = 0x00010001;             // RB_BLENDCONTROL: one times the new colour, nothing of the old

using Bytes = std::vector<uint8_t>;

Bytes read_file(const std::string &path)
{
    std::ifstream f(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}

// The game's directory of its archives: 24-byte entries, sorted by the name's hash.
struct Entry { uint32_t name, archive, sector, sector_again, size, checksum; };
uint32_t name_hash(const std::string &name)
{
    uint32_t h = ~0u;
    for (char c : name) h = h * 33 + (uint8_t)toupper(c);
    return h;
}

struct Image                                // default.xex as it lies in memory
{
    static constexpr uint32_t BASE = 0x82000000;
    Bytes bytes;
    uint32_t word(uint32_t address) const
    {
        uint32_t v = 0;
        if (address >= BASE && address - BASE + 4 <= bytes.size()) memcpy(&v, &bytes[address - BASE], 4);
        return __builtin_bswap32(v);
    }
    uint8_t byte(uint32_t address) const { return address >= BASE && address - BASE < bytes.size() ? bytes[address - BASE] : 0; }
    std::string text(uint32_t address) const
    {
        std::string s;
        for (; byte(address) && s.size() < 256; address++) s += (char)byte(address);
        return s;
    }
    std::vector<uint32_t> code(uint32_t address, uint32_t dwords) const
    {
        std::vector<uint32_t> w(dwords);
        for (uint32_t i = 0; i < dwords; i++) w[i] = word(address + i * 4);
        return w;
    }
};

// The libraries were made on a PC: numbers have their low byte first, a text its length before it.
struct Library
{
    Bytes bytes;
    size_t at = 0;
    bool good = true;
    uint32_t number()
    {
        uint32_t v = 0;
        if (bytes.size() - at < 4) return good = false, at = bytes.size(), 0;
        memcpy(&v, &bytes[at], 4);
        return at += 4, v;
    }
    uint32_t count(uint32_t most)                       // a number that cannot be larger in a whole file
    {
        const uint32_t n = number();
        return n <= most ? n : (good = false, 0);
    }
    const uint8_t *data(uint32_t size)
    {
        if (bytes.size() - at < size) return good = false, nullptr;
        const uint8_t *p = bytes.data() + at;
        return at += size, p;
    }
    std::string text()
    {
        const uint32_t size = count(256);
        const uint8_t *p = data(size);
        return p ? std::string((const char *)p, size) : std::string();
    }
};
std::string lower(std::string s)
{
    for (char &c : s) c = (char)tolower((uint8_t)c);
    return s;
}

// The game's attribute database (record 9775379A) holds its render states. It is in the engine's own format: a list of collections, each with
// the hashes of its name and class, and a list of pointers from there into a block of values.
class States
{
public:
    States(Bytes file, const Image &image) : bytes(std::move(file)), program(image)
    {
        if (bytes.size() < 0x24) return;
        uint32_t head[8];
        memcpy(head, &bytes[4], sizeof head);                   // the outer header is a PC's
        values = head[6], list = head[7];
        for (size_t at = list; at + 8 <= bytes.size();)
        {
            const uint32_t kind = word(at), size = word(at + 4);
            if (size < 8 || size > bytes.size() - at) break;
            if (kind == 0x4461744E) data = at, data_end = at + size;                                    // "DatN"
            if (kind == 0x5074724E) pointers = at + 8, pointers_end = at + size;                        // "PtrN"
            at += size;
        }
    }
    // RB_BLENDCONTROL of the first two targets as the state of this name sets them.
    bool blend(const std::string &name, uint32_t out[2]) const
    {
        constexpr uint32_t BLEND_STATES = 0x881A67EF, FACTORS = 0x830EC610;                             // a class; the program's table of factors
        const uint32_t key = hash(name);
        for (size_t at = data; at + 0x30 <= data_end; at += 4)
        {
            if (word(at) != key || word(at + 4) != BLEND_STATES) continue;
            const size_t state = target((uint32_t)(at + 0x2C - list));
            if (!state || state + 112 > bytes.size()) return false;
            for (uint32_t i = 0; i < 2; i++)
            {
                // The state: switches, alpha test, then four targets each of source, destination, operation, and the same three for alpha.
                const auto field = [&](uint32_t row) { return word(state + 16 + row * 16 + i * 4); };
                const auto factor = [&](uint32_t row) { return program.word(FACTORS + std::min(field(row), 15u) * 4) & 31; };
                if (field(2) || field(5)) return false;         // no state of this game does anything but add
                out[i] = bytes[state + 4] ? factor(0) | factor(1) << 8 | factor(3) << 16 | factor(4) << 24 : NO_BLENDING;
            }
            return true;
        }
        return false;
    }

private:
    uint32_t word(size_t at) const
    {
        uint32_t v = 0;
        if (at + 4 <= bytes.size()) memcpy(&v, &bytes[at], 4);
        return __builtin_bswap32(v);
    }
    size_t target(uint32_t from) const                          // where the pointer at `from` (counted from the list) leads
    {
        bool in_list = false;
        for (size_t at = pointers; at + 12 <= pointers_end; at += 12)
        {
            const uint32_t kind = word(at + 4) >> 16, block = word(at + 4) & 0xFFFF;
            if (kind == 2) in_list = !block;                    // the pointers that follow stand in this block
            else if (kind == 3 && in_list && word(at) == from && block == 1) return values + (size_t)word(at + 8);
        }
        return 0;
    }
    static uint32_t hash(const std::string &name)               // Bob Jenkins' hash of 1996 (public domain), with the engine's start value
    {
        uint32_t a = 0x9E3779B9, b = a, c = 0xABCDEF00;
        const auto mix = [&] {
            a = (a - b - c) ^ c >> 13, b = (b - c - a) ^ a << 8, c = (c - a - b) ^ b >> 13;
            a = (a - b - c) ^ c >> 12, b = (b - c - a) ^ a << 16, c = (c - a - b) ^ b >> 5;
            a = (a - b - c) ^ c >> 3, b = (b - c - a) ^ a << 10, c = (c - a - b) ^ b >> 15;
        };
        size_t at = 0;
        const auto part = [&](size_t from) {
            uint32_t v = 0;
            for (size_t i = 0; i < 4 && from + i < name.size(); i++) v |= (uint32_t)(uint8_t)name[from + i] << (8 * i);
            return v;
        };
        for (; name.size() - at >= 12; at += 12) a += part(at), b += part(at + 4), c += part(at + 8), mix();
        a += part(at), b += part(at + 4), c += (uint32_t)name.size() + (part(at + 8) << 8), mix();
        return c;
    }
    Bytes bytes;
    const Image &program;
    size_t values = 0, list = 0, data = 0, data_end = 0, pointers = 0, pointers_end = 0;
};

using Layout = std::vector<gpu::VertexElement>;
// The program's tables that turn the libraries' names into Direct3D's numbers.
struct Names
{
    std::map<std::string, uint32_t> usages, sizes, types;
    explicit Names(const Image &image)
    {
        constexpr uint32_t USAGES = 0x830EC474, USAGE_COUNT = 11, USAGE_NUMBERS = 0x830EC53C;
        constexpr uint32_t TYPES = 0x830EC4A0, TYPE_COUNT = 18, SIZES = 0x830EC4F0, NUMBERS = 0x830EC568;
        for (uint32_t i = 0; i < USAGE_COUNT; i++) usages[image.text(image.word(USAGES + i * 4))] = image.word(USAGE_NUMBERS + i * 4);
        for (uint32_t i = 0; i < TYPE_COUNT; i++)
        {
            const std::string name = image.text(image.word(TYPES + i * 4));
            sizes[name] = image.word(SIZES + i * 4), types[name] = image.word(NUMBERS + i * 4);
        }
    }
};

std::map<std::string, Layout> layouts(Library file, const Names &names, bool &good)
{
    std::map<std::string, Layout> all;
    for (uint32_t n = file.count(4096); n && file.good; n--)
    {
        file.number();
        const std::string effect = lower(file.text());
        file.number();
        for (uint32_t details = file.count(16); details && file.good; details--)
        {
            file.text();
            for (uint32_t consoles = file.count(16); consoles && file.good; consoles--)
            {
                const bool ours = file.text() == "XENON";
                Layout layout;
                std::map<uint32_t, uint32_t> end;               // of each stream's vertex so far
                for (uint32_t parts = file.count(32); parts && file.good; parts--)
                {
                    const uint32_t stream = file.number();
                    std::string usage = file.text();
                    const std::string type = file.text();
                    if (!ours) continue;
                    const uint32_t index = !usage.empty() && isdigit((uint8_t)usage.back()) ? (uint32_t)(usage.back() - '0') : 0;
                    while (!usage.empty() && isdigit((uint8_t)usage.back())) usage.pop_back();
                    if (!names.usages.count(usage) || !names.types.count(type)) { file.good = false; break; }
                    layout.push_back({stream, end[stream], names.types.at(type), names.usages.at(usage), index});
                    end[stream] += names.sizes.at(type);
                }
                if (ours) all.try_emplace(effect, layout);
            }
            for (uint32_t samplers = file.count(64); samplers && file.good; samplers--)
                for (int i = 0; i < 6; i++) file.text();
        }
    }
    good = file.good && !all.empty();
    return all;
}

std::map<std::string, gpu::DiscShader> shaders(Library file, bool &good)
{
    std::map<std::string, gpu::DiscShader> all;
    for (uint32_t n = file.count(4096); n && file.good; n--)
    {
        const std::string name = lower(file.text());
        const uint32_t size = file.number();
        const uint8_t *p = file.data(size);
        gpu::DiscShader s;
        if (p && gpu::read_container(p, size, s)) all[name] = std::move(s);
        else file.good = false;
    }
    good = file.good && !all.empty();
    return all;
}
}   // namespace

bool gpu::port_draw_recipe(const std::string &game_dir, const std::string &image_dir, DrawRecipe &recipe, std::string &error)
{
    const Image image{read_file(image_dir + "/image.bin")};
    const Bytes directory = read_file(game_dir + "/NFS/ZDIR.BIN");
    std::ifstream archive(game_dir + "/NFS/00GLOBAL.BIN", std::ios::binary);
    if (image.bytes.empty() || directory.empty() || !archive) return error = "the game's files cannot be read", false;
    const auto library = [&](uint32_t name) {
        Library file;
        for (size_t at = 0; at + sizeof(Entry) <= directory.size(); at += sizeof(Entry))
        {
            Entry e;
            memcpy(&e, &directory[at], sizeof e);
            if (e.name != name || e.archive || e.size > 16 << 20) continue;
            file.bytes.resize(e.size);
            archive.seekg((std::streamoff)e.sector * 2048);
            if (!archive.read((char *)file.bytes.data(), e.size)) file.bytes.clear();
            break;
        }
        return file;
    };
    constexpr uint32_t SHADERS = 0x55483C87;                    // the directory holds only a hash of each name; the other two are known by name
    bool good[2];
    const std::map<std::string, Layout> known = layouts(library(name_hash("effects\\UsagesLibrary.bin")), Names(image), good[0]);
    const std::map<std::string, DiscShader> all = shaders(library(SHADERS), good[1]);
    Library effects = library(name_hash("effects\\EffectsLibrary.bin"));
    if (!good[0] || !good[1]) return error = "the game's libraries of shaders cannot be read", false;

    const auto once = [](std::vector<uint32_t> &list, uint32_t value) { if (std::find(list.begin(), list.end(), value) == list.end()) list.push_back(value); };
    auto add = [&](const std::vector<uint32_t> &vertex, const std::vector<uint32_t> &pixel, const uint32_t blend[2], int generated = -1) {
        auto p = std::find_if(recipe.pairs.begin(), recipe.pairs.end(), [&](const DrawPair &q) { return q.vertex == vertex && q.pixel == pixel && q.generated == generated; });
        if (p == recipe.pairs.end()) p = recipe.pairs.insert(p, {vertex, pixel, false, {}, {}, generated});
        once(p->blends, blend[0]), once(p->second_blends, blend[1]);
    };
    const States states(library(0x9775379A).bytes, image);
    uint32_t see_through[2];
    if (!states.blend("blend", see_through)) return error = "the game's render states cannot be read", false;
    const auto find = [&](const std::string &effect, const std::string &function, const std::string &version) -> const DiscShader * {
        if (function.empty() || version.size() < 4) return nullptr;             // "vs_3_0": "effect.function.v3"
        const auto it = all.find(effect + "." + lower(function) + "." + version[0] + version[3]);
        return it != all.end() ? &it->second : nullptr;
    };
    const uint32_t count = effects.count(4096);
    uint32_t missing = 0;
    for (uint32_t n = 0; n < count && effects.good; n++)
    {
        effects.number(), effects.text();
        const std::string effect = lower(effects.text());
        effects.data(66);                                       // which of the engine's settings it reads
        for (uint32_t techniques = effects.count(256); techniques && effects.good; techniques--)
        {
            const std::string technique = effects.text();
            for (uint32_t passes = effects.count(64); passes && effects.good; passes--)
            {
                std::string part[8];                            // pass, depth, blend and raster state by name, then function and version of both shaders
                for (std::string &p : part) p = effects.text();
                if (!effects.good) break;
                const DiscShader *vertex = find(effect, part[4], part[5]), *pixel = find(effect, part[6], part[7]);
                const auto layout = known.find(effect);
                const std::vector<uint32_t> fits = vertex && layout != known.end() ? with_layout(*vertex, layout->second) : std::vector<uint32_t>();
                uint32_t blend[2];
                if (fits.empty() || (!pixel && !part[6].empty()) || !states.blend(part[2], blend)) { x360_log("game", "effect %s, %s: incomplete", effect.c_str(), technique.c_str()), missing++; continue; }
                add(fits, pixel ? pixel->code : std::vector<uint32_t>(), blend, pixel ? pixel->generated : -1);
                // The game sets two states by itself: a car that fades is drawn see-through, and the second target of the smoke keeps the
                // blending of the draw before.
                if (part[2] == "car") add(fits, pixel ? pixel->code : std::vector<uint32_t>(), see_through, pixel ? pixel->generated : -1);
                if (part[2] == "smokegeo_blend") add(fits, pixel ? pixel->code : std::vector<uint32_t>(), (const uint32_t[2]){blend[0], see_through[1]}, pixel ? pixel->generated : -1);
            }
        }
    }
    if (!effects.good || !count || effects.at + 16 < effects.bytes.size()) return error = "the game's library of effects cannot be read", false;
    if (missing) return error = std::to_string(missing) + " passes of the game's effects have no shader, vertex layout or blend state", false;
    // Direct3D's own clear of a rectangle, in the program itself.
    recipe.pairs.push_back({without_rest(normal_form(image.code(0x820D63E8, 27))), without_rest(image.code(0x820D63A0, 9)), true, {NO_BLENDING}, {}});
    for (const auto &[name, s] : all) if (!s.pixel) recipe.originals.push_back(s);
    x360_log("game", "%u effects, %zu pairs of shaders", count, recipe.pairs.size());
    return true;
}
