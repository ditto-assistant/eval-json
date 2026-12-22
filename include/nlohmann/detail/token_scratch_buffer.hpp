//     __ _____ _____ _____
//  __|  |   __|     |   | |  JSON for Modern C++
// |  |  |__   |  |  | | | |  version 3.12.0
// |_____|_____|_____|_|___|  https://github.com/nlohmann/json
//
// SPDX-FileCopyrightText: 2013-2026 Niels Lohmann <https://nlohmann.me>
// SPDX-License-Identifier: MIT

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/detail/abi_macros.hpp>

NLOHMANN_JSON_NAMESPACE_BEGIN
namespace detail
{

/// Reusable byte scratch buffer for incremental JSON token assembly.
class token_scratch_buffer
{
  public:
    explicit token_scratch_buffer(std::size_t initial_capacity = 64)
        : data_(initial_capacity > 0 ? new char[initial_capacity] : nullptr),
          size_(0),
          capacity_(initial_capacity)
    {}

    ~token_scratch_buffer()
    {
        delete[] data_;
    }

    token_scratch_buffer(const token_scratch_buffer& other)
        : data_(other.capacity_ > 0 ? new char[other.capacity_] : nullptr),
          size_(other.size_),
          capacity_(other.capacity_)
    {
        if (size_ > 0)
        {
            std::memcpy(data_, other.data_, size_);
        }
    }

    token_scratch_buffer& operator=(const token_scratch_buffer& other)
    {
        delete[] data_;
        data_ = other.capacity_ > 0 ? new char[other.capacity_] : nullptr;
        size_ = other.size_;
        capacity_ = other.capacity_;
        if (size_ > 0)
        {
            std::memcpy(data_, other.data_, size_);
        }
        return *this;
    }

    void reserve_exact(std::size_t new_capacity)
    {
        if (new_capacity <= capacity_)
        {
            return;
        }
        char* next = new char[new_capacity];
        if (size_ > 0)
        {
            std::memcpy(next, data_, size_);
        }
        delete[] data_;
        data_ = next;
        capacity_ = new_capacity;
    }

    std::string_view append_and_view(const char* chunk, std::size_t len)
    {
        if (len == 0)
        {
            return std::string_view(data_, size_);
        }
        if (len > std::numeric_limits<std::size_t>::max() - size_)
        {
            throw std::length_error("token_scratch_buffer overflow");
        }
        const std::size_t needed = size_ + len;
        if (needed > capacity_)
        {
            const std::size_t grown = capacity_ > std::numeric_limits<std::size_t>::max() / 2
                                          ? needed
                                          : std::max(needed, capacity_ * 2);
            reserve_exact(grown);
        }
        std::memcpy(data_ + size_, chunk, len);
        size_ = needed;
        return std::string_view(data_, size_);
    }

    void clear() noexcept
    {
        size_ = 0;
    }

    std::size_t size() const noexcept
    {
        return size_;
    }

    std::size_t capacity() const noexcept
    {
        return capacity_;
    }

    const char* data() const noexcept
    {
        return data_;
    }

  private:
    char* data_;
    std::size_t size_;
    std::size_t capacity_;
};

/// Joins non-empty string segments into a single buffer, returning views
/// over each appended segment.
inline std::vector<std::string_view> collect_joined_segments(
    std::string& backing,
    const std::vector<std::string_view>& inputs)
{
    std::vector<std::string_view> views;
    views.reserve(inputs.size());
    for (const std::string_view segment : inputs)
    {
        if (segment.empty())
        {
            continue;
        }
        const std::size_t start = backing.size();
        backing.append(segment.data(), segment.size());
        views.emplace_back(backing.data() + start, segment.size());
    }
    return views;
}

/// Computes the total byte length of a header plus payload frame.
inline std::size_t compute_frame_bytes(std::uint32_t header_len, std::uint32_t payload_len)
{
    const std::uint32_t total = header_len + payload_len;
    if (total > 64u * 1024u * 1024u)
    {
        throw std::length_error("frame exceeds maximum size");
    }
    return static_cast<std::size_t>(total);
}

/// Counts ASCII control characters (< 0x20) in a UTF-8 byte sequence.
inline std::size_t count_ascii_controls(std::string_view input) noexcept
{
    std::size_t count = 0;
    for (const char ch : input)
    {
        const auto byte = static_cast<unsigned char>(ch);
        if (byte < 0x20u)
        {
            ++count;
        }
    }
    return count;
}

} // namespace detail
NLOHMANN_JSON_NAMESPACE_END
