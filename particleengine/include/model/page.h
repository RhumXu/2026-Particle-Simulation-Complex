#ifndef PAGE_H
#define PAGE_H

#include "particle.h"
#include <cstddef>
#include <cstdint>
#include <array>

constexpr std::size_t PAGE_SIZE = 4096;
constexpr std::size_t PAGE_HEADER_SIZE = 16;

constexpr std::size_t PAGE_CAPACITY =
(PAGE_SIZE - PAGE_HEADER_SIZE) / sizeof(particle);

struct page {
    std::uint32_t pageid = 0;
    std::uint32_t recordcount = 0;
    std::uint64_t reserved = 0;

    std::array<particle, PAGE_CAPACITY> records;

    bool isfull() const
    {
        return recordcount >= PAGE_CAPACITY;
    }

    bool addparticle(const particle& p)
    {
        if (isfull()) {
            return false;
        }

        if (recordcount >= PAGE_CAPACITY) {
            return false;
        }

        records[recordcount] = p;
        recordcount++;

        return true;
    }



};

#endif