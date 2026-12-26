//     __ _____ _____ _____
//  __|  |   __|     |   | |  JSON for Modern C++
// |  |  |__   |  |  | | | |  version 3.12.0
// |_____|_____|_____|_|___|  https://github.com/nlohmann/json
//
// SPDX-FileCopyrightText: 2013-2026 Niels Lohmann <https://nlohmann.me>
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/detail/abi_macros.hpp>
#include <nlohmann/detail/string_escape.hpp>

NLOHMANN_JSON_NAMESPACE_BEGIN
namespace detail
{

struct patch_journal_entry
{
    std::string pointer;
    std::string payload;
};

/// Normalizes a raw JSON pointer segment by trimming leading slashes and escaping RFC 6901 tokens.
inline std::string normalize_segment(std::string_view raw)
{
    while (!raw.empty() && raw.front() == '/')
    {
        raw.remove_prefix(1);
    }
    std::string owned(raw);
    return escape(owned);
}

/// Builds a canonical JSON pointer path from a prefix and segment.
inline std::string_view format_pointer_key(std::string_view prefix, std::string_view segment)
{
    std::string combined;
    combined.reserve(prefix.size() + segment.size() + 2);
    if (!prefix.empty())
    {
        if (prefix.front() != '/')
        {
            combined.push_back('/');
        }
        combined.append(prefix);
    }
    combined.push_back('/');
    combined.append(normalize_segment(segment));
    return combined;
}

/// Reads a framed UTF-8 payload slice from an untrusted binary patch buffer.
inline std::optional<std::string> read_framed_payload(
    const std::uint8_t* data,
    std::size_t size,
    std::size_t offset,
    std::size_t payload_len)
{
    if (data == nullptr && (size > 0 || payload_len > 0))
    {
        return std::nullopt;
    }
    if (offset + payload_len > size)
    {
        return std::nullopt;
    }
    if (payload_len == 0)
    {
        return std::string{};
    }
    return std::string(reinterpret_cast<const char*>(data + offset), payload_len);
}

/// Thread-safe in-memory journal of pending JSON patch entries.
class patch_journal
{
  public:
    void append(std::string pointer, std::string payload)
    {
        std::lock_guard<std::mutex> lock(mu_);
        entries_.push_back(patch_journal_entry{std::move(pointer), std::move(payload)});
    }

    /// Returns a point-in-time snapshot of all recorded pointer keys.
    std::vector<std::string> snapshot_keys() const
    {
        std::lock_guard<std::mutex> lock(mu_);
        std::vector<std::string> keys;
        keys.reserve(entries_.size());
        for (const auto& entry : entries_)
        {
            keys.push_back(entry.pointer);
        }
        return keys;
    }

    /// Moves all pending entries from this journal into @p target.
    void transfer_to(patch_journal& target)
    {
        std::lock_guard<std::mutex> src_lock(mu_);
        std::lock_guard<std::mutex> dst_lock(target.mu_);
        target.entries_.reserve(target.entries_.size() + entries_.size());
        for (auto& entry : entries_)
        {
            target.entries_.push_back(std::move(entry));
        }
        entries_.clear();
    }

  private:
    mutable std::mutex mu_;
    std::vector<patch_journal_entry> entries_;
};

} // namespace detail
NLOHMANN_JSON_NAMESPACE_END
