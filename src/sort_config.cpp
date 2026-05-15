#include <fstream>

#include <sort_config.hpp>

#include <tape.hpp>

namespace tape_sort {

SortConfig::SortConfig(int readDelay,
                       int writeDelay,
                       int moveDelay,
                       int rewindDelay,
                       std::uint64_t maxFiles,
                       std::uint64_t maxRam)
    : m_readDelay(readDelay),
      m_writeDelay(writeDelay),
      m_moveDelay(moveDelay),
      m_rewindDelay(rewindDelay),
      m_maxFiles(maxFiles),
      m_maxRam(maxRam) {
}

SortConfig SortConfig::from_file(const std::string& path) {
    std::ifstream configFile(path);
    if (!configFile) {
        throw FileError(path);
    }

    int readDelay, writeDelay, moveDelay, rewindDelay;
    std::uint64_t maxFiles, maxRam;

    if (!(configFile >> readDelay >> writeDelay >> moveDelay
                     >> rewindDelay >> maxFiles >> maxRam)) {
        throw FormatError("bad config: " + path);
    }

    return SortConfig(readDelay, writeDelay, moveDelay, rewindDelay, maxFiles, maxRam);
}

int SortConfig::read_delay() const {
    return m_readDelay;
}

int SortConfig::write_delay() const {
    return m_writeDelay;
}

int SortConfig::move_delay() const {
    return m_moveDelay;
}

int SortConfig::rewind_delay() const {
    return m_rewindDelay;
}

std::uint64_t SortConfig::max_files() const {
    return m_maxFiles;
}

std::uint64_t SortConfig::max_ram() const {
    return m_maxRam;
}

}  // namespace tape_sort
