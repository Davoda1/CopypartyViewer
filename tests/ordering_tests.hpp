// Copyright (C) 2026 davoda1 — SPDX-License-Identifier: MIT
#pragma once
#include "core.hpp"
#include <algorithm>
#include <string>
#include <vector>

inline void ordering_tests(void (*require)(bool, const char*)) {
    using namespace cpv;
    using Names = std::vector<std::string>;
    auto make_entry = [](const std::string& name, bool directory = false) {
        Entry entry;
        entry.name = name;
        entry.directory = directory;
        entry.path = "/here/" + name + (directory ? "/" : "");
        entry.terminal_line_ansi = "row " + name;
        return entry;
    };
    auto names = [](const std::vector<Entry>& entries) {
        Names result;
        for (const auto& entry : entries) result.push_back(entry.name);
        return result;
    };
    auto check_order = [&](const Names& expected, const char* message) {
        std::vector<Entry> rows;
        for (auto it = expected.rbegin(); it != expected.rend(); ++it) rows.push_back(make_entry(*it));
        sort_entries(rows, 0, false);
        require(names(rows) == expected, message);
        sort_entries(rows, 0, true);
        require(names(rows) == Names(expected.rbegin(), expected.rend()), "reverse Name ordering");
        sort_entries(rows, 0, false);
        require(names(rows) == expected, "repeated Name sorting is deterministic");
        for (const auto& entry : rows) {
            require(entry.path == "/here/" + entry.name && entry.terminal_line_ansi == "row " + entry.name,
                    "the verified path and Retro row travel with the displayed name");
        }
    };

    check_order({}, "empty listing");
    check_order({"Item1", "Item9", "Item10"}, "trailing counters");
    check_order({"1-start", "9-start", "10-start"}, "leading counters");
    check_order({"RePort-1-final.txt", "Report-9-final.txt", "report-10-final.txt"},
                "case-folded middle counters");
    check_order({"café #2.3.txt", "café #2.10.txt", "café #10.1.txt"}, "multiple fields and UTF-8");
    check_order({"A0", "A00", "A02", "A2", "A10"}, "spelling breaks numeric ties");
    check_order({"Part01-Disk10", "Part1-Disk11", "Part2-Disk1"}, "later fields break padded ties");
    check_order({"File" + std::string(512, '9'), "File1" + std::string(512, '0')},
                "arbitrary precision counters");
    check_order({"1.0.5", "1.1.0", "1.9.9", "1.10.0"}, "dotted version components");
    check_order({"App-v1.9.zip", "App-v1.10.0.zip", "App-v2.zip", "App-v10.2.3.zip"},
                "marked versions with varying component counts");
    check_order({"App-v1.0.0-alpha.9.zip", "App-v1.0.0-beta.1.zip", "App-v1.0.0-RC.2.zip",
                 "App-v1.0.0-rc.10.zip", "App-v1.0.0.zip", "App-v1.0.1-dev.zip"},
                "prerelease stages and revisions precede the matching final build");
    check_order({"app-1.10.0-rc1-x64.tar.gz", "app-1.10.0-x64.tar.gz", "app-1.11.0-x64.tar.gz"},
                "terminal version stage before platform and compound extension");
    check_order({"Part-10-draft", "Part-2-final"}, "different suffixes have independent patterns");
    check_order({"a2", "a11x", "a10"}, "unrelated names retain their slots across a comparison cycle");
    check_order({"x2.md", "x10.txt", "x10.md", "x3.zip"}, "extensions retain independent patterns");

    std::vector<Entry> mixed{make_entry("a10"), make_entry("a20", true),
                             make_entry("a2"), make_entry("a3", true)};
    sort_entries(mixed, 0, false);
    require(names(mixed) == Names{"a3", "a20", "a2", "a10"}, "folder and file patterns stay separate");
    sort_entries(mixed, 0, true);
    require(names(mixed) == Names{"a20", "a3", "a10", "a2"}, "folders first in descending order");
    mixed[0].size_known = mixed[2].size_known = true;
    mixed[0].size = mixed[2].size = 100;
    mixed[1].modified = mixed[3].modified = 1;
    for (int column : {1, 2}) for (bool reverse : {false, true}) for (bool sizes : {false, true}) {
        auto reference = mixed;
        std::stable_sort(reference.begin(), reference.end(), [&](const Entry& a, const Entry& b) {
            return entry_less(a, b, column, reverse, sizes);
        });
        sort_entries(mixed, column, reverse, sizes);
        require(names(mixed) == names(reference), "Size and Modified use the established ordering");
    }
}
