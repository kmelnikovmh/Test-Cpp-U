#ifndef SORT_HPP_
#define SORT_HPP_

#include <string>
#include <vector>

#include <tape.hpp>

namespace tape_sort {

struct SortError : std::runtime_error {
    explicit SortError(const std::string& msg);
};

struct ConfigError : SortError {
    explicit ConfigError(const std::string& msg);
};

class ITapeSorter {
protected:
    ITapeManager& m_manager;
    std::uint64_t m_maxFiles;
    std::uint64_t m_maxRam;

    ITapeSorter(ITapeManager& manager, std::uint64_t maxFiles, std::uint64_t maxRam);

public:
    virtual ~ITapeSorter() = default;
    virtual void sort(ITape& input, ITape& output) = 0;
};

class ExternalTapeSorter final : public ITapeSorter {
private:
    std::uint64_t chunk_size() const;
    std::unique_ptr<ITape> merge_tapes(ITape& a, ITape& b);
    void merge_all(std::vector<std::unique_ptr<ITape>>& pool);

public:
    ExternalTapeSorter(ITapeManager& manager, std::uint64_t maxFiles, std::uint64_t maxRam);

    std::unique_ptr<ITape> sort_chunk(ITape& input);
    void merge_into(ITape& target, ITape& source);

    void sort(ITape& input, ITape& output) override;
};
}  // namespace tape_sort

#endif
