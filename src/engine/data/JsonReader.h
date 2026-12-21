// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/data/Load.h"
#include "engine/data/LoadError.h"
#include "engine/data/LoadFailure.h"

#include <cstdint>
#include <expected>
#include <filesystem>
#include <fstream>
#include <functional>
#include <limits>
#include <nlohmann/json.hpp>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace guitarcomposer::data
{

using Json = nlohmann::json;

inline constexpr std::int32_t kSupportedVersion = 1;
inline constexpr auto kFormatKey = "format";
inline constexpr auto kVersionKey = "version";
inline constexpr auto kLowestInteger = std::numeric_limits<std::int32_t>::min();
inline constexpr auto kHighestInteger = std::numeric_limits<std::int32_t>::max();

class Reader
{
  public:
    Reader(const LoadScope&, std::string documentName) : document_(std::move(documentName)) {}

    [[noreturn]] void fail(std::string path, std::string message) const
    {
        throw LoadFailure(LoadError{.document = document_, .path = std::move(path), .message = std::move(message)});
    }

    template <typename ReadEntry>
    void forEachEntry(std::string_view text, std::string_view format, const std::string& arrayKey,
                      const ReadEntry& readEntry) const;

    template <typename Item, typename ReadEntry>
    std::vector<Item> loadEntries(std::string_view text, std::string_view format, const std::string& arrayKey,
                                  const ReadEntry& readEntry) const;

  private:
    [[nodiscard]] static bool hasFormat(const Json& root, const std::string_view expectedFormat)
    {
        return root.contains(kFormatKey) && root[kFormatKey].is_string() &&
               root[kFormatKey].get_ref<const std::string&>() == expectedFormat;
    }

    [[nodiscard]] Json parse(std::string_view text, std::string_view expectedFormat) const;

    std::string document_;
};

class Entry
{
  public:
    Entry(const Reader& reader, const Json& json, std::string path)
        : reader_(reader), json_(json), path_(std::move(path))
    {
    }
    Entry(const Reader&&, const Json&, std::string) = delete;
    Entry(const Reader&, const Json&&, std::string) = delete;

    [[noreturn]] void fail(std::string message) const { reader_.fail(path_, std::move(message)); }

    [[noreturn]] void fail(const std::string& key, std::string message) const
    {
        reader_.fail(pathOf(key), std::move(message));
    }

    [[noreturn]] void fail(const std::string& key, const std::size_t index, std::string message) const
    {
        reader_.fail(itemPath(pathOf(key), index), std::move(message));
    }

    [[nodiscard]] Entry object(const std::string& key) const
    {
        if (!json_.contains(key) || !json_[key].is_object())
        {
            fail(key, "missing object");
        }
        return Entry(reader_, json_[key], pathOf(key));
    }

    [[nodiscard]] std::string string(const std::string& key) const
    {
        return requiredValue<std::string>(key, &Json::is_string, "string");
    }

    [[nodiscard]] std::string optionalString(const std::string& key) const
    {
        return optionalValue<std::string>(key, &Json::is_string, {}, "string");
    }

    [[nodiscard]] std::vector<std::string> stringList(const std::string& key) const
    {
        std::vector<std::string> result;
        if (!json_.contains(key))
        {
            return result;
        }
        const auto& values = json_[key];
        if (!values.is_array())
        {
            fail(key, "expected an array of strings");
        }
        for (std::size_t i = 0; i < values.size(); ++i)
        {
            if (!values[i].is_string())
            {
                fail(key, i, "expected a string");
            }
            result.push_back(values[i].get<std::string>());
        }
        return result;
    }

    [[nodiscard]] std::int32_t integer(const std::string& key, const std::int32_t min, const std::int32_t max) const
    {
        if (!json_.contains(key))
        {
            fail(key, "missing integer");
        }
        return integerAt(key, min, max);
    }

    [[nodiscard]] std::int32_t optionalInteger(const std::string& key, const std::int32_t defaultValue) const
    {
        if (!json_.contains(key))
        {
            return defaultValue;
        }
        return integerAt(key, kLowestInteger, kHighestInteger);
    }

    [[nodiscard]] std::vector<std::int32_t> integerList(const std::string& key, const std::int32_t min,
                                                        const std::int32_t max) const
    {
        const auto& values = array(key);
        std::vector<std::int32_t> result;
        for (std::size_t i = 0; i < values.size(); ++i)
        {
            const auto value = integerIn(values[i], min, max);
            if (!value)
            {
                fail(key, i, rangeError(min, max));
            }
            result.push_back(*value);
        }
        return result;
    }

    [[nodiscard]] bool boolean(const std::string& key) const
    {
        return requiredValue<bool>(key, &Json::is_boolean, "boolean");
    }

    [[nodiscard]] bool optionalBoolean(const std::string& key) const
    {
        return optionalValue<bool>(key, &Json::is_boolean, false, "boolean");
    }

    template <typename Find>
    auto lookUp(const std::string& key, const Find& find) const -> std::invoke_result_t<const Find&, const std::string&>
    {
        const auto id = string(key);
        auto found = find(id);
        if (!found)
        {
            fail(key, "unknown " + key + " \"" + id + "\"");
        }
        return found;
    }

    template <typename ReadEntry> void forEachObject(const std::string& key, const ReadEntry& readEntry) const
    {
        const auto& entries = array(key);
        const auto path = pathOf(key);
        for (std::size_t index = 0; index < entries.size(); ++index)
        {
            if (!entries[index].is_object())
            {
                fail(key, index, "expected an object");
            }
            readEntry(Entry(reader_, entries[index], itemPath(path, index)));
        }
    }

  private:
    static std::string itemPath(const std::string& parent, const std::size_t index)
    {
        return parent + "[" + std::to_string(index) + "]";
    }

    [[nodiscard]] std::string pathOf(const std::string& key) const { return path_.empty() ? key : path_ + "." + key; }

    template <typename Value, typename IsType>
    [[nodiscard]] Value requiredValue(const std::string& key, const IsType isType, const std::string_view what) const
    {
        if (!json_.contains(key) || !std::invoke(isType, json_[key]))
        {
            fail(key, "missing " + std::string(what));
        }
        return json_[key].get<Value>();
    }

    template <typename Value, typename IsType>
    [[nodiscard]] Value optionalValue(const std::string& key, const IsType isType, Value fallback,
                                      const std::string_view what) const
    {
        if (!json_.contains(key))
        {
            return fallback;
        }
        if (!std::invoke(isType, json_[key]))
        {
            fail(key, "must be a " + std::string(what));
        }
        return json_[key].get<Value>();
    }

    [[nodiscard]] const Json& array(const std::string& key) const
    {
        if (!json_.contains(key) || !json_[key].is_array())
        {
            fail(key, "missing array");
        }
        return json_[key];
    }

    [[nodiscard]] static std::optional<std::int32_t> integerIn(const Json& value, const std::int32_t min,
                                                               const std::int32_t max)
    {
        const auto inRange = [&](const auto number)
        { return std::cmp_greater_equal(number, min) && std::cmp_less_equal(number, max); };
        if (!value.is_number_integer() ||
            !(value.is_number_unsigned() ? inRange(value.get<std::uint64_t>()) : inRange(value.get<std::int64_t>())))
        {
            return std::nullopt;
        }
        return value.get<std::int32_t>();
    }

    [[nodiscard]] static std::string rangeError(const std::int32_t min, const std::int32_t max)
    {
        return "must be an integer from " + std::to_string(min) + " to " + std::to_string(max);
    }

    [[nodiscard]] std::int32_t integerAt(const std::string& key, const std::int32_t min, const std::int32_t max) const
    {
        const auto value = integerIn(json_[key], min, max);
        if (!value)
        {
            fail(key, rangeError(min, max));
        }
        return *value;
    }

    const Reader& reader_;
    const Json& json_;
    std::string path_;
};

inline Json Reader::parse(const std::string_view text, const std::string_view expectedFormat) const
{
    Json root;
    try
    {
        root = Json::parse(text);
    }
    catch (const Json::exception& error)
    {
        fail("$", std::string("invalid JSON: ") + error.what());
    }

    if (!root.is_object())
    {
        fail("$", "expected a JSON object");
    }
    if (!hasFormat(root, expectedFormat))
    {
        fail(kFormatKey, "expected format \"" + std::string(expectedFormat) + "\"");
    }
    if (const auto version = Entry(*this, root, "").integer(kVersionKey, kLowestInteger, kHighestInteger);
        version != kSupportedVersion)
    {
        fail(kVersionKey, "unsupported version " + std::to_string(version));
    }
    return root;
}

template <typename ReadEntry>
void Reader::forEachEntry(const std::string_view text, const std::string_view format, const std::string& arrayKey,
                          const ReadEntry& readEntry) const
{
    const auto root = parse(text, format);
    Entry(*this, root, "").forEachObject(arrayKey, readEntry);
}

template <typename Item, typename ReadEntry>
std::vector<Item> Reader::loadEntries(const std::string_view text, const std::string_view format,
                                      const std::string& arrayKey, const ReadEntry& readEntry) const
{
    std::vector<Item> result;
    std::set<std::string> ids;
    forEachEntry(text, format, arrayKey,
                 [&](const Entry& entry)
                 {
                     auto id = entry.string("id");
                     if (!ids.insert(id).second)
                     {
                         entry.fail("id", "duplicate id \"" + id + "\"");
                     }
                     result.push_back(readEntry(entry, std::move(id)));
                 });
    return result;
}

inline std::expected<std::string, LoadError> readFile(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        return std::unexpected(LoadError{.document = path.string(), .path = "$", .message = "cannot read file"});
    }
    std::ostringstream contents;
    contents << stream.rdbuf();
    return contents.str();
}

} // namespace guitarcomposer::data
