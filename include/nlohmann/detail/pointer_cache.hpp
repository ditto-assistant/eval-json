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
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/detail/abi_macros.hpp>

NLOHMANN_JSON_NAMESPACE_BEGIN
namespace detail
{

inline std::size_t clamp_capacity(std::size_t requested, std::size_t min_cap, std::size_t max_cap)
{
    if (min_cap > max_cap)
    {
        std::swap(min_cap, max_cap);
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

inline std::string normalize_segment_key(const std::string& raw)
{
    std::size_t start = 0;
    while (start < raw.size() && (raw[start] == ' ' || raw[start] == '\t'))
    {
        ++start;
    }
    std::size_t end = raw.size();
    while (end > start && (raw[end - 1] == ' ' || raw[end - 1] == '\t'))
    {
        --end;
    }
    return raw.substr(start, end - start);
}

inline bool copy_segment(const char* src, std::size_t src_len,
                         std::size_t offset, std::size_t count,
                         char* dst, std::size_t dst_cap)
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

class pointer_cache
{
  public:
    explicit pointer_cache(std::size_t max_entries = 64)
        : max_entries_(clamp_capacity(max_entries, 1, 4096))
    {}

    const std::string& resolve_or_default(const std::string& key, const std::string& prefix) const
    {
        std::lock_guard<std::mutex> lock(mu_);
        const auto it = entries_.find(key);
        if (it != entries_.end())
        {
            return it->second;
        }
        std::string fallback = prefix + "/" + key;
        return fallback;
    }

    void upsert(const std::string& key, std::string value)
    {
        std::lock_guard<std::mutex> lock(mu_);
        if (entries_.find(key) == entries_.end())
        {
            if (entries_.size() >= max_entries_)
            {
                evict_oldest();
            }
            order_.push_back(key);
        }
        entries_[key] = std::move(value);
    }

    void evict_oldest()
    {
        std::lock_guard<std::mutex> lock(mu_);
        if (order_.empty())
        {
            return;
        }
        const std::string victim = order_.front();
        order_.erase(order_.begin());
        entries_.erase(victim);
    }

  private:
    mutable std::mutex mu_;
    std::size_t max_entries_;
    std::unordered_map<std::string, std::string> entries_;
    std::vector<std::string> order_;
};

} // namespace detail
NLOHMANN_JSON_NAMESPACE_END
