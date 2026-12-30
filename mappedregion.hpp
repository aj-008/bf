#pragma once
#include <cstdint>

class MappedRegion {
  public:
    explicit MappedRegion(std::size_t size);
    ~MappedRegion();

    MappedRegion(const MappedRegion &) = delete;
    MappedRegion &operator=(const MappedRegion &) = delete;

    void protect(std::size_t offset, std::size_t length, int prot);
    uint8_t *data() const { return base_; }

  private:
    uint8_t *base_;
    std::size_t size_;
};
