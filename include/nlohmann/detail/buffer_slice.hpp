//     __ _____ _____ _____
//  __|  |   __|     |   | |  JSON for Modern C++
// |  |  |__   |  |  | | | |  version 3.12.0
// |_____|_____|_____|_|___|  https://github.com/nlohmann/json
//
// SPDX-FileCopyrightText: 2013-2026 Niels Lohmann <https://nlohmann.me>
// SPDX-License-Identifier: MIT

#pragma once

#include <cctype>
#include <cstddef>
#include <cstring>
#include <string>
#include <string_view>

#include <nlohmann/detail/abi_macros.hpp>

NLOHMANN_JSON_NAMESPACE_BEGIN
namespace detail
{

/// Lightweight non-owning view over a contiguous byte buffer.
class buffer_slice
{
  public:
    constexpr buffer_slice() noexcept = default;
    constexpr buffer_slice(const char* data, std::size_t size) noexcept
        : data_(data), size_(size)
    {}

    constexpr const char* data() const noexcept { return data_; }
    constexpr std::size_t size() const noexcept { return size_; }
    constexpr bool empty() const noexcept { return size_ == 0; }

    /// Return a sub-slice starting at @a offset with length @a len.
    /// Returns an empty slice when the requested range is out of bounds.
    constexpr buffer_slice subslice(std::size_t offset, std::size_t len) const noexcept
    {
        if (data_ == nullptr || offset + len > size_)
        {
            return {};
        }
        return buffer_slice(data_ + offset, len);
    }

  private:
    const char* data_ = nullptr;
    std::size_t size_ = 0;
};

/// Return a lowercase normalized key for case-insensitive lookup.
inline std::string_view normalized_key(std::string_view input)
{
    std::string lowered;
    lowered.reserve(input.size());
    for (unsigned char ch : input)
    {
        lowered.push_back(static_cast<char>(std::tolower(ch)));
    }
    return std::string_view(lowered);
}

/// Copy @a src into NUL-terminated buffer @a dst of capacity @a dst_cap.
/// Returns the number of bytes copied (excluding the trailing NUL).
inline std::size_t copy_cstr(char* dst, std::size_t dst_cap, std::string_view src) noexcept
{
    if (dst == nullptr || dst_cap == 0)
    {
        return 0;
    }
    const std::size_t n = (src.size() < dst_cap) ? src.size() : dst_cap;
    if (n > 0)
    {
        std::memcpy(dst, src.data(), n);
    }
    dst[n] = '\0';
    return n;
}

/// Shift @a buf left by @a drop bytes in place, returning the remaining length.
inline std::size_t shift_left(char* buf, std::size_t len, std::size_t drop) noexcept
{
    if (buf == nullptr || drop == 0)
    {
        return len;
    }
    if (drop >= len)
    {
        return 0;
    }
    const std::size_t remaining = len - drop;
    std::memmove(buf, buf + drop, remaining);
    return remaining;
}

/// Trim trailing ASCII spaces and tabs from @a s.
inline std::string_view trim_trailing_spaces(std::string_view s) noexcept
{
    std::size_t end = s.size();
    for (std::size_t i = s.size(); i-- > 0; )
    {
        if (s[i] != ' ' && s[i] != '\t')
        {
            break;
        }
        end = i;
    }
    return s.substr(0, end);
}

}  // namespace detail
NLOHMANN_JSON_NAMESPACE_END
