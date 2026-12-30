#pragma once

#include <cstddef>
#include <cstdint>

// Owns an anonymous private mapping
// Starts as PROT_NONE
class MappedRegion {
  public:
    explicit MappedRegion(std::size_t size);
    ~MappedRegion();

    MappedRegion(const MappedRegion &) = delete;
    MappedRegion &operator=(const MappedRegion &) = delete;

    // offset must be page aligned; [offset, offset + length) must be
    // inside the region
    void protect(std::size_t offset, std::size_t length, int prot);

    uint8_t *data() { return base_; }
    const uint8_t *data() const { return base_; }
    std::size_t size() const { return size_; }

  private:
    uint8_t *base_;
    std::size_t size_;
};
