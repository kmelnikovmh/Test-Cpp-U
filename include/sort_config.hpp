#ifndef TAPE_CONFIG_HPP_
#define TAPE_CONFIG_HPP_

#include <cstdint>
#include <string>

namespace tape_sort {

class SortConfig {
private:
    int m_readDelay;
    int m_writeDelay;
    int m_moveDelay;
    int m_rewindDelay;
    std::uint64_t m_maxFiles;
    std::uint64_t m_maxRam;

public:
    SortConfig(int readDelay,
               int writeDelay,
               int moveDelay,
               int rewindDelay,
               std::uint64_t maxFiles,
               std::uint64_t maxRam);

    static SortConfig from_file(const std::string& path);

    int read_delay() const;
    int write_delay() const;
    int move_delay() const;
    int rewind_delay() const;
    std::uint64_t max_files() const;
    std::uint64_t max_ram() const;
};

}  // namespace tape_sort

#endif
