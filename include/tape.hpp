#ifndef TAPE_HPP_
#define TAPE_HPP_

#include <cstdint>
#include <filesystem>
#include <set>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <sort_config.hpp>

namespace tape_sort {

struct TapeError : std::runtime_error {
    explicit TapeError(const std::string& msg);
};

struct FileError : TapeError {
    explicit FileError(const std::string& msg);
};

struct FormatError : TapeError {
    explicit FormatError(const std::string& msg);
};

class ITape {
private:
    SortConfig m_config;
    std::uint64_t m_pos = 0;
    bool m_allRead = false;

protected:
    explicit ITape(const SortConfig& config);

    std::uint64_t position() const;
    void check_eof();
    void reset_pos();
    void move_forward();
    void wait(int ms) const;

    virtual int read_impl() = 0;
    virtual void write_impl(int value) = 0;
    virtual void next_impl();
    virtual void rewind_impl();

public:
    virtual ~ITape() = default;

    virtual std::uint64_t size() const = 0;
    virtual bool is_eof() const;

    virtual int read();
    virtual void write(int value);
    virtual bool next_pos();
    virtual void rewind();

    const SortConfig& config() const;
};

class ITapeManager {
private:
    SortConfig m_config;
    std::uint64_t m_counter = 0;
    bool m_keepFiles = false;
    std::string m_fileLabel = "tape";

protected:
    explicit ITapeManager(const SortConfig& config);

    const SortConfig& config() const;
    std::uint64_t next_id();
    bool keep_files() const;
    const std::string& file_label() const;

public:
    virtual ~ITapeManager() = default;

    virtual std::unique_ptr<ITape> create_tape(const std::string& path,
                                               std::uint64_t count) const = 0;
    virtual std::unique_ptr<ITape> open_tape(const std::string& path) const = 0;
    virtual std::uint64_t tape_size(const std::string& path) const = 0;

    virtual std::unique_ptr<ITape> create_temp_tape(std::uint64_t count) = 0;
    virtual std::unique_ptr<ITape> make_temp_tape(const std::vector<int>& values);

    virtual bool is_same_tape(const ITape& a, const ITape& b) const = 0;
    virtual std::unique_ptr<ITape> reopen_tape(const ITape& tape) const = 0;
    virtual void replace_tape(ITape& target, ITape& source) const = 0;
    virtual void remove_tape(ITape& tape) const = 0;
    virtual std::string debug_name(const ITape& tape) const = 0;
    virtual void reset_log() const = 0;
    virtual void append_log(const std::string& line) const = 0;
    virtual void reset();
    void set_keep_files(bool keep);
    void set_file_label(std::string label);
    bool is_keep_files() const;
};

class BaseFileTapeManager : public ITapeManager {
private:
    std::filesystem::path m_tmpDir;
    mutable std::set<std::string> m_tempFiles;

    bool is_temp_path(const std::string& path) const;
    std::string temp_files_info(const std::string& prefix,
                                const std::string& fileName) const;

protected:
    BaseFileTapeManager(const std::string& tmpPath, const SortConfig& config);
    std::string next_temp_path();

public:
    std::unique_ptr<ITape> create_temp_tape(std::uint64_t count) override;

    bool is_same_tape(const ITape& a, const ITape& b) const override;
    std::unique_ptr<ITape> reopen_tape(const ITape& tape) const override;
    void replace_tape(ITape& target, ITape& source) const override;
    void remove_tape(ITape& tape) const override;
    std::string debug_name(const ITape& tape) const override;
    void reset_log() const override;
    void append_log(const std::string& line) const override;
};

class BaseFileTape : public ITape {
private:
    std::string m_path;

protected:
    BaseFileTape(const std::string& path, const SortConfig& config);

    virtual void open_file() = 0;
    virtual void close_file();
    virtual void update_size(std::uint64_t newSize) = 0;

public:
    const std::string& file_path() const;

    void close_for_removal();
    void close_for_replace();
    void finish_replace(std::uint64_t newSize);
};

}  // namespace tape_sort

#endif
