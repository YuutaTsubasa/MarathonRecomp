#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "xcontent_file_system.h"

namespace fs = std::filesystem;

static std::optional<fs::path> find_game_package(const fs::path& input) {
    if (fs::is_regular_file(input)) {
        if (!XContentFileSystem::check(input)) {
            return std::nullopt;
        }

        auto vfs = XContentFileSystem::create(input);
        if (vfs && vfs->exists("default.xex")) {
            return input;
        }

        return std::nullopt;
    }

    if (!fs::is_directory(input)) {
        return std::nullopt;
    }

    for (const auto& entry : fs::recursive_directory_iterator(input)) {
        if (!entry.is_regular_file()) {
            continue;
        }

        const fs::path candidate = entry.path();
        if (!XContentFileSystem::check(candidate)) {
            continue;
        }

        auto vfs = XContentFileSystem::create(candidate);
        if (vfs && vfs->exists("default.xex")) {
            return candidate;
        }
    }

    return std::nullopt;
}

static bool write_file(const fs::path& path, const std::vector<uint8_t>& data) {
    std::ofstream out(path, std::ios::binary);
    if (!out.is_open()) {
        return false;
    }

    out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    return !out.bad();
}

int main(int argc, char** argv) {
    fs::path input = "_ROM";
    fs::path output = "MarathonRecompLib/private";

    if (argc >= 2) {
        input = argv[1];
    }

    if (argc >= 3) {
        output = argv[2];
    }

    auto game_package = find_game_package(input);
    if (!game_package.has_value()) {
        std::cerr << "Could not find a valid LIVE/GOD package containing default.xex under: " << input << "\n";
        return 1;
    }

    std::cout << "Using package: " << *game_package << "\n";

    auto vfs = XContentFileSystem::create(*game_package);
    if (!vfs) {
        std::cerr << "Failed to open package as XContent: " << *game_package << "\n";
        return 1;
    }

    const std::vector<std::pair<std::string, std::string>> required = {
        {"default.xex", "default.xex"},
        {"xenon/archives/shader.arc", "shader.arc"},
        {"xenon/archives/shader_lt.arc", "shader_lt.arc"},
    };

    std::error_code ec;
    fs::create_directories(output, ec);
    if (ec) {
        std::cerr << "Failed to create output directory: " << output << " (" << ec.message() << ")\n";
        return 1;
    }

    for (const auto& [source_path, output_name] : required) {
        if (!vfs->exists(source_path)) {
            std::cerr << "Missing required file in package: " << source_path << "\n";
            return 1;
        }

        std::vector<uint8_t> bytes(vfs->getSize(source_path));
        if (bytes.empty()) {
            std::cerr << "File has zero size in package: " << source_path << "\n";
            return 1;
        }

        if (!vfs->load(source_path, bytes.data(), bytes.size())) {
            std::cerr << "Failed to read file from package: " << source_path << "\n";
            return 1;
        }

        fs::path out_path = output / output_name;
        if (!write_file(out_path, bytes)) {
            std::cerr << "Failed to write file: " << out_path << "\n";
            return 1;
        }

        std::cout << "Extracted " << source_path << " -> " << out_path << " (" << bytes.size() << " bytes)\n";
    }

    std::cout << "Extraction complete.\n";
    return 0;
}
