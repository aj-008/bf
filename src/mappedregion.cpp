#include "mappedregion.hpp"
#include <cerrno>
#include <stdexcept>
#include <sys/mman.h>
#include <system_error>

MappedRegion::MappedRegion(std::size_t size) : size_(size) {
    void *p =
        mmap(nullptr, size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED)
        throw std::system_error(errno, std::generic_category(), "mmap");
    base_ = static_cast<uint8_t *>(p);
}

MappedRegion::~MappedRegion() { munmap(base_, size_); }

void MappedRegion::protect(std::size_t offset, std::size_t length, int prot) {
    if (offset > size_ || length > size_ - offset)
        throw std::out_of_range("MappedRegion::protect: range outside region");
    if (mprotect(base_ + offset, length, prot))
        throw std::system_error(errno, std::generic_category(), "mprotect");
}
