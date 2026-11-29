#pragma once

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace Nexora::Loader {

class FileReader {
public:
    FileReader() = default;
    ~FileReader();

    FileReader(const FileReader&) = delete;
    FileReader& operator=(const FileReader&) = delete;

    bool Open(const std::string& path);
    void Close();

    bool IsOpen() const;
    std::uint64_t Size() const;

    bool Read(
        std::uint64_t offset,
        std::uint8_t* destination,
        std::size_t length
    );

    bool Read(
        std::uint64_t offset,
        std::size_t length,
        std::vector<std::uint8_t>& output
    );

private:
    std::ifstream file_;
    std::uint64_t file_size_ = 0;
};

}
