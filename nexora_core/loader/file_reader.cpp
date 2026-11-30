#include "file_reader.h"

#include <limits>
#include <new>
#include <stdexcept>

#if defined(__unix__) || defined(__APPLE__)
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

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

bool FileReader::OpenFd(int descriptor) {
    Close();

#if defined(__unix__) || defined(__APPLE__)
    if (descriptor < 0) {
        return false;
    }

    int duplicate;
    do {
        duplicate = ::fcntl(descriptor, F_DUPFD_CLOEXEC, 0);
    } while (duplicate < 0 && errno == EINTR);

    if (duplicate < 0) {
        return false;
    }

    struct stat info {};
    if (::fstat(duplicate, &info) != 0 ||
        !S_ISREG(info.st_mode) ||
        info.st_size < 0) {
        ::close(duplicate);
        return false;
    }

    fd_ = duplicate;
    file_size_ = static_cast<std::uint64_t>(info.st_size);
    return true;
#else
    (void)descriptor;
    return false;
#endif
}

void FileReader::Close() {
    if (file_.is_open()) {
        file_.close();
    }

#if defined(__unix__) || defined(__APPLE__)
    if (fd_ >= 0) {
        ::close(fd_);
    }
#endif

    fd_ = -1;
    file_.clear();
    file_size_ = 0;
}

bool FileReader::IsOpen() const {
    return fd_ >= 0 || file_.is_open();
}

std::uint64_t FileReader::Size() const {
    return file_size_;
}

bool FileReader::Read(
    std::uint64_t offset,
    std::uint8_t* destination,
    std::size_t length
) {
    if (!IsOpen()) {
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

#if defined(__unix__) || defined(__APPLE__)
    if (fd_ >= 0) {
        if (offset > static_cast<std::uint64_t>(
                std::numeric_limits<off_t>::max())) {
            return false;
        }

        std::size_t completed = 0;

        while (completed < length) {
            const std::uint64_t position =
                offset + static_cast<std::uint64_t>(completed);

            if (position > static_cast<std::uint64_t>(
                    std::numeric_limits<off_t>::max())) {
                return false;
            }

            const std::size_t remaining = length - completed;
            const std::size_t chunk_limit =
                static_cast<std::size_t>(
                    std::numeric_limits<ssize_t>::max()
                );
            const std::size_t chunk =
                remaining < chunk_limit ? remaining : chunk_limit;

            ssize_t count;
            do {
                count = ::pread(
                    fd_,
                    destination + completed,
                    chunk,
                    static_cast<off_t>(position)
                );
            } while (count < 0 && errno == EINTR);

            if (count <= 0) {
                return false;
            }

            completed += static_cast<std::size_t>(count);
        }

        return true;
    }
#endif

    if (!file_.is_open()) {
        return false;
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

    if (!IsOpen() ||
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
