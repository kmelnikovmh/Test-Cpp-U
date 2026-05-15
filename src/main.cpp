#include <iostream>
#include <filesystem>
#include <memory>
#include <string>

#include <binary_file_tape.hpp>
#include <sort.hpp>
#include <sort_config.hpp>
#include <tape.hpp>
#include <text_file_tape.hpp>

namespace {

const std::string TMP_DIR = "tmp/";

bool is_text_path(const std::string& path) {
    return std::filesystem::path(path).extension() == ".txt";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 4 && argc != 5) {
        std::cout << "Usage: tape-sort <config> <input> <output> [--keep-temp-files]\n";
        return 1;
    }
    const std::string configPath = argv[1];
    const std::string inputPath = argv[2];
    const std::string outputPath = argv[3];
    const bool keepFiles = argc == 5;

    try {
        if (keepFiles && std::string(argv[4]) != "--keep-temp-files") {
            throw tape_sort::SortError("Unknown option: " + std::string(argv[4]));
        }
        if (inputPath == outputPath) {
            throw tape_sort::SortError("Input and output are same");
        }
        if (is_text_path(inputPath) != is_text_path(outputPath)) {
            throw tape_sort::SortError("Different file formats");
        }

        tape_sort::SortConfig config = tape_sort::SortConfig::from_file(configPath);
        std::unique_ptr<tape_sort::ITapeManager> manager;
        if (is_text_path(inputPath)) {
            manager = std::make_unique<tape_sort::TextTapeManager>(TMP_DIR, config);
        } else {
            manager = std::make_unique<tape_sort::BinaryTapeManager>(TMP_DIR, config);
        }
        manager->set_keep_files(keepFiles);

        auto inputTape = manager->open_tape(inputPath);
        auto outputTape = manager->create_tape(outputPath, 0);

        tape_sort::ExternalTapeSorter sorter(*manager, config.max_files(), config.max_ram());
        sorter.sort(*inputTape, *outputTape);
        return 0;
    } catch (const tape_sort::TapeError& e) {
        std::cout << e.what() << "\n";
    } catch (const tape_sort::SortError& e) {
        std::cout << e.what() << "\n";
    } catch (const std::ios_base::failure& e) {
        std::cout << e.what() << "\n";
    } catch (const std::exception& e) {
        std::cout << "Unexpected error:\n"
                  << "  - " << e.what() << "\n";
    }
    return 1;
}
