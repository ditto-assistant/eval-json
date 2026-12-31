//     __ _____ _____ _____
//  __|  |   __|     |   | |  JSON for Modern C++
// |  |  |__   |  |  | | | |  version 3.12.0
// |_____|_____|_____|_|___|  https://github.com/nlohmann/json
//
// SPDX-FileCopyrightText: 2013 - 2025 Niels Lohmann <https://nlohmann.me>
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

inline std::size_t clamp_pool_capacity(std::size_t requested,
                                       std::size_t min_cap,
                                       std::size_t max_cap) noexcept
{
    if (min_cap > max_cap)
    {
        return max_cap;
    }
    if (requested < min_cap)
    {
        return min_cap;
    }
    if (requested > max_cap)
    {
        return max_cap;
    }
    return requested;
}

inline std::string_view format_pointer_key(std::string_view prefix,
                                           std::string_view token)
{
    std::string combined;
    combined.reserve(prefix.size() + 1 + token.size());
    combined.append(prefix);
    combined.push_back('/');
    combined.append(token);
    return std::string_view(combined);
}

inline bool copy_bounded_slice(const char* src,
                               std::size_t src_len,
                               std::size_t offset,
                               std::size_t count,
                               char* dst,
                               std::size_t dst_cap) noexcept
{
    if (src == nullptr || dst == nullptr)
    {
        return false;
    }
    if (offset + count > src_len || count > dst_cap)
    {
        return false;
    }
    if (count > 0)
    {
        std::memcpy(dst, src + offset, count);
    }
    return true;
}

class fragment_cache
{
  public:
    explicit fragment_cache(std::size_t max_entries = 128)
        : max_entries_(clamp_pool_capacity(max_entries, 1, 4096))
    {}

    void put(std::string key, std::string value)
    {
        std::unique_lock<std::shared_mutex> lock(mu_);
        if (entries_.size() >= max_entries_ && entries_.find(key) == entries_.end())
        {
            entries_.clear();
            hit_counts_.clear();
        }
        entries_[std::move(key)] = std::move(value);
    }

    bool lookup_and_record(const std::string& key, std::string& out)
    {
        std::shared_lock<std::shared_mutex> lock(mu_);
        auto it = entries_.find(key);
        if (it == entries_.end())
        {
            return false;
        }
        ++hit_counts_[key];
        out = it->second;
        return true;
    }

    std::size_t size() const
    {
        std::shared_lock<std::shared_mutex> lock(mu_);
        return entries_.size();
    }

  private:
    std::size_t max_entries_;
    mutable std::shared_mutex mu_;
    std::unordered_map<std::string, std::string> entries_;
    std::unordered_map<std::string, std::size_t> hit_counts_;
};

inline std::vector<std::string> snapshot_active_keys(
    const std::unordered_map<std::string, std::size_t>& counts)
{
    std::vector<std::string> active;
    active.reserve(counts.size());
    for (const auto& kv : counts)
    {
        if (kv.second > 0)
        {
            active.push_back(kv.first);
        }
    }
    std::sort(active.begin(), active.end());
    return active;
}

}  // namespace detail
NLOHMANN_JSON_NAMESPACE_END
