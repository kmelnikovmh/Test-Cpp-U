#include <algorithm>
#include <exception>
#include <vector>

#include <sort.hpp>

namespace tape_sort {

namespace {

std::string pool_info(const std::vector<std::unique_ptr<ITape>>& pool,
                      const ITapeManager& manager,
                      const std::string& prefix) {
    std::string line = prefix + " size=" + std::to_string(pool.size()) + " [";
    for (size_t i = 0; i < pool.size(); ++i) {
        if (i != 0) {
            line += ", ";
        }
        line += manager.debug_name(*pool[i]);
    }
    line += "]";
    return line;
}

}  // namespace

SortError::SortError(const std::string& msg) : std::runtime_error(msg) {}

ConfigError::ConfigError(const std::string& msg)
    : SortError("Bad sort config: " + msg) {}

ITapeSorter::ITapeSorter(ITapeManager& manager,
                         std::uint64_t maxFiles,
                         std::uint64_t maxRam)
    : m_manager(manager), m_maxFiles(maxFiles), m_maxRam(maxRam) {}

ExternalTapeSorter::ExternalTapeSorter(ITapeManager& manager,
                                       std::uint64_t maxFiles,
                                       std::uint64_t maxRam)
    : ITapeSorter(manager, maxFiles, maxRam) {
    if (m_maxRam < sizeof(int)) {
        throw ConfigError("max_ram is too small");
    }
    if (m_maxFiles == 0) {
        throw ConfigError("max_files is zero");
    }
}

std::uint64_t ExternalTapeSorter::chunk_size() const {
    return m_maxRam / sizeof(int);
}

std::unique_ptr<ITape> ExternalTapeSorter::sort_chunk(ITape& input) {
    std::vector<int> buffer;
    std::uint64_t maxElems = chunk_size();

    for (std::uint64_t i = 0; i < maxElems && !input.is_eof(); ++i) {
        buffer.push_back(input.read());
        input.next_pos();
    }
    std::sort(buffer.begin(), buffer.end());

    m_manager.set_file_label("run");
    return m_manager.make_temp_tape(buffer);
}

std::unique_ptr<ITape> ExternalTapeSorter::merge_tapes(ITape& a, ITape& b) {
    m_manager.set_file_label("merge");
    auto mergeTape = m_manager.create_temp_tape(a.size() + b.size());
    bool aOk = !a.is_eof();
    bool bOk = !b.is_eof();

    int aVal = aOk ? a.read() : 0;
    int bVal = bOk ? b.read() : 0;

    while (aOk && bOk) {
        if (aVal <= bVal) {
            mergeTape->write(aVal);
            mergeTape->next_pos();
            a.next_pos();
            aOk = !a.is_eof();
            if (aOk) {
                aVal = a.read();
            }
        } else {
            mergeTape->write(bVal);
            mergeTape->next_pos();
            b.next_pos();
            bOk = !b.is_eof();
            if (bOk) {
                bVal = b.read();
            }
        }
    }

    while (aOk) {
        mergeTape->write(aVal);
        mergeTape->next_pos();
        a.next_pos();
        aOk = !a.is_eof();
        if (aOk) {
            aVal = a.read();
        }
    }

    while (bOk) {
        mergeTape->write(bVal);
        mergeTape->next_pos();
        b.next_pos();
        bOk = !b.is_eof();
        if (bOk) {
            bVal = b.read();
        }
    }

    mergeTape->rewind();
    return mergeTape;
}

void ExternalTapeSorter::merge_into(ITape& target, ITape& source) {
    auto mergeTape = merge_tapes(target, source);
    m_manager.replace_tape(target, *mergeTape);
}

void ExternalTapeSorter::merge_all(std::vector<std::unique_ptr<ITape>>& pool) {
    while (pool.size() > 1) {
        m_manager.append_log(
            pool_info(pool, m_manager, "merge-round-start"));
        std::vector<std::unique_ptr<ITape>> nextPool;

        for (size_t i = 0; i < pool.size(); i += 2) {
            if (i + 1 == pool.size()) {
                nextPool.push_back(std::move(pool[i]));
                continue;
            }

            auto& a = pool[i];
            auto& b = pool[i + 1];
            auto merged = merge_tapes(*a, *b);

            if (!m_manager.is_keep_files()) {
                m_manager.remove_tape(*a);
                m_manager.remove_tape(*b);
            }

            nextPool.push_back(std::move(merged));
        }

        pool = std::move(nextPool);
        m_manager.append_log(
            pool_info(pool, m_manager, "merge-round-end"));
    }
}

void ExternalTapeSorter::sort(ITape& input, ITape& output) {
    if (m_manager.is_same_tape(input, output)) {
        throw SortError("Input and output are same");
    }
    if (input.size() == 0) {
        return;
    }

    std::vector<std::unique_ptr<ITape>> pool;

    while (!input.is_eof()) {
        pool.push_back(sort_chunk(input));
        m_manager.append_log(
            pool_info(pool, m_manager, "bucket-added"));

        if (pool.size() == (size_t)m_maxFiles) {
            m_manager.append_log(
                "pool-limit-reached max_files=" + std::to_string(m_maxFiles));
            merge_all(pool);

            merge_into(output, *pool[0]);

            for (auto& tape : pool) {
                m_manager.remove_tape(*tape);
            }
            pool.clear();

            m_manager.reset();
        }
    }

    if (!pool.empty()) {
        m_manager.append_log(
            pool_info(pool, m_manager, "final-pool-before-merge"));
        merge_all(pool);

        merge_into(output, *pool[0]);

        m_manager.remove_tape(*pool[0]);
    }
}
}  // namespace tape_sort
