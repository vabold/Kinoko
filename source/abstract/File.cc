#include "File.hh"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>

namespace Kinoko::Abstract::File {

/// @brief Loads a game file into the current heap
/// @param path The file's path within the game's filesystem, such as
/// `/Race/Course/castle_course.szs`. A leading slash is ignored
/// @param size Set to the file's size in bytes
/// @return A pointer to the file's contents, allocated from the current heap
/// @details If the `KINOKO_FILESYSTEM_ROOT` environment variable is set, the path is relative to
/// it. Otherwise, the path is relative to the current working directory. Panics if the file can't
/// be opened or its size or data can't be read.
u8 *Load(const char *path, size_t &size) {
    char filepath[256];

    if (path[0] == '/') {
        path++;
    }

    const char *root = std::getenv("KINOKO_FILESYSTEM_ROOT");

    if (root && root[0] != '\0') {
        // path relative to KINOKO_FILESYSTEM_ROOT
#ifdef _WIN32
        const char separator = '\\';
#else
        const char separator = '/';
#endif

        size_t rootLen = std::strlen(root);
        bool rootEndsWithSep = root[rootLen - 1] == separator;

        if (rootEndsWithSep) {
            std::snprintf(filepath, sizeof(filepath), "%s%s", root, path);
        } else {
            std::snprintf(filepath, sizeof(filepath), "%s%c%s", root, separator, path);
        }
    } else {
        // Path relative to current working directory
        std::snprintf(filepath, sizeof(filepath), "%s", path);
    }

    std::ifstream file(filepath, std::ios::binary);
    if (!file) {
        std::error_code ec;
        std::filesystem::path fullPath = std::filesystem::absolute(filepath, ec).lexically_normal();
        PANIC("Failed to load file %s! (KINOKO_FILESYSTEM_ROOT=%s)\n"
              "Kinoko needs files from a Mario Kart Wii disc.\n"
              "For instructions on extracting these files, view the README at: "
              "https://github.com/vabold/Kinoko",
                ec ? filepath : fullPath.string().c_str(), root ? root : "(unset)");
    }

    file.seekg(0, std::ios::end);
    size = file.tellg();
    file.seekg(0, std::ios::beg);

    if (!file) {
        PANIC("Error when getting file size of %s", path);
    }

    u8 *buffer = static_cast<u8 *>(EGG::egg_alloc(size, 4));
    file.read(reinterpret_cast<char *>(buffer), size);

    if (!file) {
        PANIC("Could not read from file %s", path);
    }

    return buffer;
}

/// @brief Loads a file from the host's filesystem, outside of the game's heaps
/// @param path The file's path, relative to the current working directory or absolute
/// @param size Set to the file's size in bytes
/// @return A pointer to the file's contents. The caller must free it with `delete[]`
/// @details Used for files that aren't part of the game, such as ghosts and test cases. Because
/// they aren't in the game's heaps, they survive scene changes and aren't part of
/// @ref Host::Context's copies of the root heap. Panics if the file can't be opened or its size
/// or data can't be read.
u8 *LoadHost(const char *path, size_t &size) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        PANIC("Failed to load file %s!", path);
    }

    file.seekg(0, std::ios::end);
    size = file.tellg();
    file.seekg(0, std::ios::beg);

    if (!file) {
        PANIC("Error when getting file size of %s", path);
    }

    u8 *buffer = new u8[size];
    file.read(reinterpret_cast<char *>(buffer), size);

    if (!file) {
        PANIC("Could not read from file %s", path);
    }

    return buffer;
}

/// @brief Writes data to the end of a file, creating the file if it doesn't exist
/// @param path The file's path
/// @param data The data to write
/// @param size The number of bytes to write
/// @details Panics if the file can't be opened or written to.
void Append(const char *path, const char *data, size_t size) {
    std::ofstream stream;
    stream.open(path, std::ios::app | std::ios::binary);

    if (stream.fail()) {
        PANIC("Failed to open file %s for write", path);
    }

    stream.write(data, size);
    stream.close();

    if (!stream) {
        PANIC("Could not write all bytes to file %s", path);
    }
}

/// @brief Deletes a file
/// @param path The file's path
/// @return 0 if the file was deleted, or a non-zero value otherwise
int Remove(const char *path) {
    return std::remove(path);
}

} // namespace Kinoko::Abstract::File
