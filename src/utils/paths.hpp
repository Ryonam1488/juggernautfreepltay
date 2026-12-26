// Copyright 2025 GDSRWave
#pragma once
#include <Geode/Geode.hpp>
#include <filesystem>
#include <string>

// Geode v6 returns asp::fs::Path instead of std::filesystem::path. These two
// helpers convert between them without breaking non-ASCII paths on Windows.
inline std::filesystem::path toStdPath(asp::fs::Path const& path) {
    return std::filesystem::path(path.native());
}

inline std::string toUtf8(std::filesystem::path const& path) {
    auto str = path.u8string();
    return std::string(str.begin(), str.end());
}
