// Copyright (C) 2026 davoda1 — SPDX-License-Identifier: MIT
#include "core.hpp"

#include <algorithm>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace cpv {
namespace {
using std::string_view;
constexpr string_view digits = "0123456789";

string_view take_digits(string_view& input) {
    const auto run = input.substr(0, input.find_first_not_of(digits));
    input.remove_prefix(run.size());
    return run;
}

// Compare decimal strings directly. A counter may be wider than uint64_t.
int compare_digits(string_view a, string_view b) {
    while (!a.empty() && a.front() == '0') a.remove_prefix(1);
    while (!b.empty() && b.front() == '0') b.remove_prefix(1);
    if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
    return a.compare(b);
}

enum class Stage { Development, Alpha, Beta, Preview, Candidate, Final };
struct Number {
    string_view components;
    Stage stage = Stage::Final;
    string_view revision;
    bool version = false;
};

// Only known release labels belong to a version. Preserve platform names,
// extensions and unrelated suffixes literally in the filename pattern.
void take_stage(string_view& input, Number& number) {
    if (input.empty() || input.front() != '-') return;
    auto rest = input.substr(1);
    const auto label = rest.substr(0, rest.find_first_not_of("abcdefghijklmnopqrstuvwxyz"));
    if (label == "dev") number.stage = Stage::Development;
    else if (label == "alpha") number.stage = Stage::Alpha;
    else if (label == "beta") number.stage = Stage::Beta;
    else if (label == "pre" || label == "preview") number.stage = Stage::Preview;
    else if (label == "rc") number.stage = Stage::Candidate;
    else return;
    rest.remove_prefix(label.size());
    if (rest.size() >= 2 && (rest.front() == '.' || rest.front() == '-') &&
        digits.find(rest[1]) != string_view::npos) rest.remove_prefix(1);
    number.revision = take_digits(rest);
    input = rest;
}

Number take_number(string_view& input, bool marked_version) {
    const auto start = input;
    Number number;
    number.components = take_digits(input);
    auto rest = input;
    int parts = 1;
    while (rest.size() >= 2 && rest.front() == '.' && digits.find(rest[1]) != string_view::npos) {
        rest.remove_prefix(1);
        take_digits(rest);
        ++parts;
    }
    // A v prefix also allows short versions such as v1.9 in a v1.10.0 series.
    if (marked_version || parts >= 3) {
        number.version = true;
        number.components = start.substr(0, start.size() - rest.size());
        input = rest;
        take_stage(input, number);
    }
    return number;
}

int compare_numbers(Number a, Number b) {
    while (!a.components.empty() && !b.components.empty()) {
        const int cmp = compare_digits(take_digits(a.components), take_digits(b.components));
        if (cmp != 0) return cmp;
        if (!a.components.empty()) a.components.remove_prefix(1); // skip the dot
        if (!b.components.empty()) b.components.remove_prefix(1);
    }
    if (a.components.empty() != b.components.empty()) return a.components.empty() ? -1 : 1;
    if (a.stage != b.stage) return a.stage < b.stage ? -1 : 1;
    return compare_digits(a.revision, b.revision);
}

// The listing parser rejects control characters, so these placeholders
// cannot collide with literal text in a decoded name.
std::string pattern(string_view name) {
    std::string result;
    while (!name.empty()) {
        const auto text = name.substr(0, name.find_first_of(digits));
        result.append(text);
        name.remove_prefix(text.size());
        if (name.empty()) break;
        const auto number = take_number(name, !text.empty() && text.back() == 'v');
        result += number.version ? '\2' : '\1';
    }
    return result;
}

// Both names have the same literal text between numeric fields. Equal
// values retain the initial spelling and path order from entry_less.
int compare_matching(string_view a, string_view b) {
    while (!a.empty()) {
        const auto offset = a.find_first_of(digits);
        if (offset == string_view::npos) break;
        const bool version = offset > 0 && a[offset - 1] == 'v';
        a.remove_prefix(offset);
        b.remove_prefix(offset);
        const int cmp = compare_numbers(take_number(a, version), take_number(b, version));
        if (cmp != 0) return cmp;
    }
    return 0;
}
} // namespace

void sort_entries(std::vector<Entry>& entries, int column, bool descending, bool show_directory_sizes) {
    std::stable_sort(entries.begin(), entries.end(), [=](const Entry& a, const Entry& b) {
        return entry_less(a, b, column, descending, show_directory_sizes);
    });
    if (column != 0 || entries.size() < 2) return;

    // Choosing lexical or numeric order pair by pair can create a cycle
    // (a2, a10, a11x). Instead, each family reuses its own alphabetical slots.
    std::vector<std::string> folded(entries.size());
    std::unordered_map<std::string, std::vector<std::size_t>> families;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& entry = entries[i];
        if (entry.name.find_first_of(digits) == std::string::npos) continue;
        folded[i] = entry.name;
        for (auto& ch : folded[i]) {
            if (ch >= 'A' && ch <= 'Z') ch = char(ch - 'A' + 'a');
        }
        auto key = pattern(folded[i]);
        if (entry.directory) key += '/';
        families[std::move(key)].push_back(i);
    }
    std::vector<Entry> sorted;
    for (const auto& family : families) {
        const auto& slots = family.second;
        if (slots.size() < 2) continue;
        auto order = slots;
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            const int cmp = compare_matching(folded[a], folded[b]);
            return descending ? cmp > 0 : cmp < 0;
        });
        sorted.clear();
        sorted.reserve(order.size());
        for (auto index : order) sorted.push_back(std::move(entries[index]));
        for (std::size_t i = 0; i < slots.size(); ++i) entries[slots[i]] = std::move(sorted[i]);
    }
}
} // namespace cpv
