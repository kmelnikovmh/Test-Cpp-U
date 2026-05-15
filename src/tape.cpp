#include <chrono>
#include <fstream>
#include <thread>

#include <tape.hpp>

namespace tape_sort {

namespace {

BaseFileTape& as_file_tape(ITape& tape) {
    auto* fileTape = dynamic_cast<BaseFileTape*>(&tape);
    if (fileTape == nullptr) {
        throw TapeError("Need file tape");
    }
    return *fileTape;
}

const BaseFileTape& as_file_tape(const ITape& tape) {
    const auto* fileTape = dynamic_cast<const BaseFileTape*>(&tape);
    if (fileTape == nullptr) {
        throw TapeError("Need file tape");
    }
    return *fileTape;
}

}  // namespace

TapeError::TapeError(const std::string& msg) : std::runtime_error(msg) {};

FileError::FileError(const std::string& msg)
    : TapeError("File error: " + msg) {};

FormatError::FormatError(const std::string& msg)
    : TapeError("Format error: " + msg) {};

BaseFileTapeManager::BaseFileTapeManager(const std::string& tmpPath, const SortConfig& config)
    : ITapeManager(config), m_tmpDir(tmpPath) {
    std::filesystem::create_directories(m_tmpDir);
}

bool BaseFileTapeManager::is_temp_path(const std::string& path) const {
    std::filesystem::path p(path);
    return p.parent_path() == m_tmpDir && p.extension() == ".temp";
}

std::string BaseFileTapeManager::temp_files_info(const std::string& prefix,
                                                  const std::string& fileName) const {
    std::string line = prefix + " file=" + fileName +
                       " temp-files=" + std::to_string(m_tempFiles.size()) + " [";
    for (auto it = m_tempFiles.begin(); it != m_tempFiles.end(); ++it) {
        if (it != m_tempFiles.begin()) {
            line += ", ";
        }
        line += *it;
    }
    line += "]";
    return line;
}

ITapeManager::ITapeManager(const SortConfig& config) : m_config(config) {}

const SortConfig& ITapeManager::config() const {
    return m_config;
}

std::uint64_t ITapeManager::next_id() {
    return m_counter++;
}

bool ITapeManager::keep_files() const {
    return m_keepFiles;
}

const std::string& ITapeManager::file_label() const {
    return m_fileLabel;
}

std::unique_ptr<ITape> ITapeManager::make_temp_tape(
    const std::vector<int>& values) {
    std::unique_ptr<ITape> tape = create_temp_tape(values.size());

    for (int val : values) {
        tape->write(val);
        tape->next_pos();
    }

    tape->rewind();
    return tape;
}

void ITapeManager::reset() {
    m_counter = 0;
}

void ITapeManager::set_keep_files(bool keep) {
    m_keepFiles = keep;
    reset_log();
}

void ITapeManager::set_file_label(std::string label) {
    m_fileLabel = std::move(label);
}

bool ITapeManager::is_keep_files() const {
    return keep_files();
}

std::string BaseFileTapeManager::next_temp_path() {
    std::filesystem::path tapePath =
        m_tmpDir / (file_label() + "_" + std::to_string(next_id()) + ".temp");
    return tapePath.string();
}

std::unique_ptr<ITape> BaseFileTapeManager::create_temp_tape(std::uint64_t count) {
    const std::string tapePath = next_temp_path();
    std::unique_ptr<ITape> tape = create_tape(tapePath, count);
    if (keep_files()) {
        const std::string fileName = std::filesystem::path(tapePath).filename().string();
        m_tempFiles.insert(fileName);
    }
    return tape;
}

bool BaseFileTapeManager::is_same_tape(const ITape& a, const ITape& b) const {
    return as_file_tape(a).file_path() == as_file_tape(b).file_path();
}

std::unique_ptr<ITape> BaseFileTapeManager::reopen_tape(const ITape& tape) const {
    return open_tape(as_file_tape(tape).file_path());
}

void BaseFileTapeManager::replace_tape(ITape& target, ITape& source) const {
    BaseFileTape& targetTape = as_file_tape(target);
    BaseFileTape& sourceTape = as_file_tape(source);
    const std::string& targetPath = targetTape.file_path();
    const std::string& sourcePath = sourceTape.file_path();
    const std::uint64_t newSize = source.size();

    targetTape.close_for_replace();
    sourceTape.close_for_removal();
    std::filesystem::remove(targetPath);
    if (keep_files()) {
        std::filesystem::copy_file(
            sourcePath, targetPath, std::filesystem::copy_options::overwrite_existing);
    } else {
        std::filesystem::rename(sourcePath, targetPath);
    }
    targetTape.finish_replace(newSize);
    if (keep_files() && is_temp_path(sourcePath)) {
        append_log(
            "temp-preserved-after-replace target=" +
            std::filesystem::path(targetPath).filename().string() +
            " source=" + std::filesystem::path(sourcePath).filename().string());
        append_log(temp_files_info(
            "temp-files-after-replace",
            std::filesystem::path(sourcePath).filename().string()));
    }
}

void BaseFileTapeManager::remove_tape(ITape& tape) const {
    if (keep_files()) {
        const BaseFileTape& fileTape = as_file_tape(tape);
        if (is_temp_path(fileTape.file_path())) {
            append_log(temp_files_info(
                "temp-kept",
                std::filesystem::path(fileTape.file_path()).filename().string()));
        }
        return;
    }
    BaseFileTape& fileTape = as_file_tape(tape);
    const std::string fileName = std::filesystem::path(fileTape.file_path()).filename().string();
    fileTape.close_for_removal();
    std::filesystem::remove(fileTape.file_path());
    if (is_temp_path(fileTape.file_path())) {
        m_tempFiles.erase(fileName);
    }
}

std::string BaseFileTapeManager::debug_name(const ITape& tape) const {
    return std::filesystem::path(as_file_tape(tape).file_path()).filename().string();
}

void BaseFileTapeManager::reset_log() const {
    std::filesystem::remove(m_tmpDir / "keep-temp-files.log");
}

void BaseFileTapeManager::append_log(const std::string& line) const {
    if (!keep_files()) {
        return;
    }

    const std::filesystem::path logPath = m_tmpDir / "keep-temp-files.log";
    std::ofstream logFile(logPath, std::ios::app);
    logFile << line << '\n';
}

ITape::ITape(const SortConfig& config) : m_config(config) {}

std::uint64_t ITape::position() const {
    return m_pos;
}

void ITape::check_eof() {
    if (size() == 0) {
        return;
    }
    if (m_pos >= size() - 1) {
        m_allRead = true;
    }
}

void ITape::reset_pos() {
    m_pos = 0;
    m_allRead = false;
}

void ITape::move_forward() {
    ++m_pos;
}

void ITape::wait(int ms) const {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

void ITape::next_impl() {}

void ITape::rewind_impl() {}

bool ITape::is_eof() const {
    if (size() == 0) {
        return true;
    }
    return m_allRead;
}

int ITape::read() {
    if (size() == 0) {
        throw TapeError("Empty tape");
    }
    if (is_eof()) {
        throw TapeError("Tape ended");
    }
    wait(m_config.read_delay());
    const int val = read_impl();
    check_eof();
    return val;
}

void ITape::write(int value) {
    wait(m_config.write_delay());
    write_impl(value);
}

bool ITape::next_pos() {
    if (size() == 0) {
        return false;
    }
    if (position() >= size() - 1) {
        return false;
    }

    wait(m_config.move_delay());
    next_impl();
    move_forward();
    return true;
}

void ITape::rewind() {
    wait(m_config.rewind_delay());
    rewind_impl();
    reset_pos();
}

const SortConfig& ITape::config() const {
    return m_config;
}

BaseFileTape::BaseFileTape(const std::string& path, const SortConfig& config)
    : ITape(config), m_path(path) {
}

void BaseFileTape::close_file() {}

const std::string& BaseFileTape::file_path() const {
    return m_path;
}

void BaseFileTape::close_for_removal() {
    close_file();
}

void BaseFileTape::close_for_replace() {
    close_file();
}

void BaseFileTape::finish_replace(std::uint64_t newSize) {
    reset_pos();
    rewind_impl();
    update_size(newSize);
    open_file();
}

}  // namespace tape_sort
