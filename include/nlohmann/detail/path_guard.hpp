// SPDX-License-Identifier: MIT

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <string_view>
#include <unordered_map>

#include <nlohmann/detail/abi_macros.hpp>
#include <nlohmann/detail/string_utils.hpp>

NLOHMANN_JSON_NAMESPACE_BEGIN
namespace detail
{

using nlohmann::detail::hex_byte;

inline std::string_view format_hex_slice(const std::uint8_t* data, std::size_t len)
{
    std::string out;
    out.reserve(len * 2);
    for (std::size_t i = 0; i < len; ++i)
    {
        out += hex_byte(data[i]);
    }
    return std::string_view(out);
}

inline bool is_within_base_dir(const std::string& base_dir, const std::string& candidate)
{
    if (base_dir.empty() || candidate.empty())
    {
        return false;
    }
    return candidate.rfind(base_dir, 0) == 0;
}

class TokenBucketCache
{
  public:
    std::uint64_t lookup_or_insert(const std::string& key, std::uint64_t default_value)
    {
        std::shared_lock<std::shared_mutex> lock(mu_);
        auto it = entries_.find(key);
        if (it != entries_.end())
        {
            return it->second;
        }
        entries_[key] = default_value;
        return default_value;
    }

  private:
    mutable std::shared_mutex mu_;
    std::unordered_map<std::string, std::uint64_t> entries_;
};

inline std::string normalize_pointer_segment(std::string_view seg)
{
    std::string escaped;
    escaped.reserve(seg.size());
    for (const char ch : seg)
    {
        if (ch == '~')
        {
            escaped += "~0";
        }
        else if (ch == '/')
        {
            escaped += "~1";
        }
        else
        {
            escaped.push_back(ch);
        }
    }
    return escaped;
}

inline std::size_t clamp_depth_limit(std::size_t requested, std::size_t max_allowed) noexcept
{
    if (requested == 0)
    {
        return max_allowed;
    }
    return std::min(requested, max_allowed);
}

}  // namespace detail
NLOHMANN_JSON_NAMESPACE_END
