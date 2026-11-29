#include "file_reader.h"

#include <limits>
#include <new>
#include <stdexcept>

namespace Nexora::Loader {

FileReader::~FileReader() {
    Close();
}

bool FileReader::Open(const std::string& path) {
    Close();

    file_.open(path, std::ios::binary | std::ios::ate);

    if (!file_.is_open()) {
        return false;
    }

    const std::streampos end = file_.tellg();

    if (end < 0) {
        Close();
        return false;
    }

    file_size_ = static_cast<std::uint64_t>(
        static_cast<std::streamoff>(end)
    );

    file_.clear();
    file_.seekg(0, std::ios::beg);

    if (!file_) {
        Close();
        return false;
    }

    return true;
}

void FileReader::Close() {
    if (file_.is_open()) {
        file_.close();
    }

    file_.clear();
    file_size_ = 0;
}

bool FileReader::IsOpen() const {
    return file_.is_open();
}

std::uint64_t FileReader::Size() const {
    return file_size_;
}

bool FileReader::Read(
    std::uint64_t offset,
    std::uint8_t* destination,
    std::size_t length
) {
    if (!file_.is_open()) {
        return false;
    }

    if (length > 0 && destination == nullptr) {
        return false;
    }

    if (offset > file_size_ ||
        static_cast<std::uint64_t>(length) > file_size_ - offset) {
        return false;
    }

    if (length == 0) {
        return true;
    }

    if (offset > static_cast<std::uint64_t>(
            std::numeric_limits<std::streamoff>::max())) {
        return false;
    }

    if (length > static_cast<std::size_t>(
            std::numeric_limits<std::streamsize>::max())) {
        return false;
    }

    file_.clear();
    file_.seekg(
        static_cast<std::streamoff>(offset),
        std::ios::beg
    );

    if (!file_) {
        return false;
    }

    file_.read(
        reinterpret_cast<char*>(destination),
        static_cast<std::streamsize>(length)
    );

    return file_.gcount() == static_cast<std::streamsize>(length);
}

bool FileReader::Read(
    std::uint64_t offset,
    std::size_t length,
    std::vector<std::uint8_t>& output
) {
    output.clear();

    if (!file_.is_open() ||
        offset > file_size_ ||
        static_cast<std::uint64_t>(length) > file_size_ - offset ||
        length > output.max_size()) {
        return false;
    }

    try {
        output.resize(length);
    } catch (const std::bad_alloc&) {
        output.clear();
        return false;
    } catch (const std::length_error&) {
        output.clear();
        return false;
    }

    if (!Read(offset, output.data(), length)) {
        output.clear();
        return false;
    }

    return true;
}

}
