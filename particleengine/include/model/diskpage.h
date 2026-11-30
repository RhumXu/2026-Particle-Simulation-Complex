#ifndef DISKPAGE_H
#define DISKPAGE_H

#include "page.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

constexpr std::size_t DISK_PAGE_SIZE = 4096;
constexpr std::size_t DISK_HEADER_SIZE = 16;
constexpr std::size_t DISK_RECORD_SIZE = 72;

constexpr std::size_t DISK_RECORD_CAPACITY =
(DISK_PAGE_SIZE - DISK_HEADER_SIZE) / DISK_RECORD_SIZE;

constexpr std::size_t DISK_UNUSED_SIZE =
DISK_PAGE_SIZE - DISK_HEADER_SIZE
- DISK_RECORD_CAPACITY * DISK_RECORD_SIZE;

struct diskpage {
    std::array<char, DISK_PAGE_SIZE> data{};
};

static_assert(sizeof(int) == 4,
    "This disk format requires 4-byte int.");

static_assert(sizeof(double) == 8,
    "This disk format requires 8-byte double.");

static_assert(sizeof(diskpage) == DISK_PAGE_SIZE,
    "Disk page must be exactly 4096 bytes.");

inline bool encode_disk_page(const page& source, diskpage& target)
{
    if (source.recordcount > DISK_RECORD_CAPACITY) {
        return false;
    }

    target.data.fill(0);

    // Header: 16 bytes
    std::memcpy(&target.data[0],
        &source.pageid, sizeof(source.pageid));

    std::memcpy(&target.data[4],
        &source.recordcount, sizeof(source.recordcount));

    // Reserved header bytes [8, 16) remain zero.

    // Particle records begin at byte 16.
    for (std::size_t i = 0; i < source.recordcount; ++i) {

        const particle& p = source.records[i];

        std::size_t offset =
            DISK_HEADER_SIZE + i * DISK_RECORD_SIZE;

        std::memcpy(&target.data[offset], &p.id, 4);
        std::memcpy(&target.data[offset + 4], &p.frame, 4);

        std::memcpy(&target.data[offset + 8], &p.mass, 8);
        std::memcpy(&target.data[offset + 16], &p.charge, 8);

        std::memcpy(&target.data[offset + 24], &p.x, 8);
        std::memcpy(&target.data[offset + 32], &p.y, 8);
        std::memcpy(&target.data[offset + 40], &p.z, 8);

        std::memcpy(&target.data[offset + 48], &p.vx, 8);
        std::memcpy(&target.data[offset + 56], &p.vy, 8);
        std::memcpy(&target.data[offset + 64], &p.vz, 8);
    }

    return true;
}

inline bool decode_disk_page(const diskpage& source, page& target)
{
    std::uint32_t pageid{};
    std::uint32_t recordcount{};

    std::memcpy(&pageid, &source.data[0], 4);
    std::memcpy(&recordcount, &source.data[4], 4);

    if (recordcount > DISK_RECORD_CAPACITY) {
        return false;
    }

    page loaded{};

    loaded.pageid = pageid;

    for (std::size_t i = 0; i < recordcount; ++i) {

        particle p{};

        std::size_t offset =
            DISK_HEADER_SIZE + i * DISK_RECORD_SIZE;

        std::memcpy(&p.id, &source.data[offset], 4);
        std::memcpy(&p.frame, &source.data[offset + 4], 4);

        std::memcpy(&p.mass, &source.data[offset + 8], 8);
        std::memcpy(&p.charge, &source.data[offset + 16], 8);

        std::memcpy(&p.x, &source.data[offset + 24], 8);
        std::memcpy(&p.y, &source.data[offset + 32], 8);
        std::memcpy(&p.z, &source.data[offset + 40], 8);

        std::memcpy(&p.vx, &source.data[offset + 48], 8);
        std::memcpy(&p.vy, &source.data[offset + 56], 8);
        std::memcpy(&p.vz, &source.data[offset + 64], 8);

        if (!loaded.addparticle(p)) {
            return false;
        }
    }

    target = loaded;

    return true;
}

#endif
#pragma once
