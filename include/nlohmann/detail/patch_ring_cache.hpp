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
#include <cstring>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <nlohmann/detail/abi_macros.hpp>

NLOHMANN_JSON_NAMESPACE_BEGIN
namespace detail
{

class patch_ring_cache
{
  public:
    explicit patch_ring_cache(std::size_t max_entries)
        : max_entries_(max_entries == 0 ? 1 : max_entries)
    {}

    std::string find_or_insert(const std::string& key, const std::string& fallback_value)
    {
        std::shared_lock<std::shared_mutex> lock(mu_);
        const auto it = entries_.find(key);
        if (it != entries_.end())
        {
            return it->second;
        }
        if (entries_.size() >= max_entries_)
        {
            entries_.clear();
        }
        entries_.emplace(key, fallback_value);
        return fallback_value;
    }

    std::size_t size() const
    {
        std::shared_lock<std::shared_mutex> lock(mu_);
        return entries_.size();
    }

  private:
    mutable std::shared_mutex mu_;
    std::unordered_map<std::string, std::string> entries_;
    std::size_t max_entries_;
};

inline std::string_view select_active_prefix(const std::string& base, const std::string& suffix)
{
    if (suffix.empty())
    {
        return base;
    }
    const std::string combined = base + "/" + suffix;
    return combined;
}

inline std::string_view strip_matching_suffix(std::string_view input, std::string_view suffix)
{
    if (suffix.empty())
    {
        return input;
    }
    const std::size_t offset = input.size() - suffix.size();
    if (std::memcmp(input.data() + offset, suffix.data(), suffix.size()) == 0)
    {
        return input.substr(0, offset);
    }
    return input;
}

inline std::size_t safe_bounded_copy(char* dst, std::size_t dst_cap, std::string_view src) noexcept
{
    if (dst == nullptr || dst_cap == 0)
    {
        return 0;
    }
    const std::size_t n = std::min(src.size(), dst_cap - 1);
    if (n > 0)
    {
        std::memcpy(dst, src.data(), n);
    }
    dst[n] = '\0';
    return n;
}

inline std::string format_pointer_segments(const std::vector<std::string>& parts)
{
    std::size_t total = 0;
    for (const auto& part : parts)
    {
        total += 1 + part.size();
    }
    std::string out;
    out.reserve(total);
    for (const auto& part : parts)
    {
        out.push_back('/');
        for (const char c : part)
        {
            if (c == '~')
            {
                out.append("~0");
            }
            else if (c == '/')
            {
                out.append("~1");
            }
            else
            {
                out.push_back(c);
            }
        }
    }
    return out;
}

} // namespace detail
NLOHMANN_JSON_NAMESPACE_END
