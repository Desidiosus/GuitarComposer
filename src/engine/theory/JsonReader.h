// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/Interval.h"

#include <algorithm>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <fstream>
#include <limits>
#include <nlohmann/json.hpp>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace guitarcomposer::theory::detail
{

using Json = nlohmann::json;

inline constexpr int kSupportedVersion = 1;
inline constexpr auto kFormatKey = "format";
inline constexpr auto kVersionKey = "version";
inline constexpr auto kFormulaKey = "formula";

class Reader
{
  public:
    static std::string itemPath(const std::string& parent, const std::size_t index)
    {
        return parent + "[" + std::to_string(index) + "]";
    }

    explicit Reader(std::string documentName) : document_(std::move(documentName)) {}

    [[nodiscard]] std::unexpected<LoadError> fail(std::string path, std::string message) const
    {
        return std::unexpected(
            LoadError{.document = document_, .path = std::move(path), .message = std::move(message)});
    }

    std::expected<Json, LoadError> parse(std::string_view text, const std::string_view expectedFormat) const
    {
        Json root;
        try
        {
            root = Json::parse(text);
        }
        catch (const Json::exception& error)
        {
            return fail("$", std::string("invalid JSON: ") + error.what());
        }

        if (!root.is_object())
        {
            return fail("$", "expected a JSON object");
        }
        if (const auto format = requiredString(root, kFormatKey, ""); !format || *format != expectedFormat)
        {
            return fail(kFormatKey, "expected format \"" + std::string(expectedFormat) + "\"");
        }
        const auto version = requiredInteger(root, kVersionKey, "", std::numeric_limits<int>::min(),
                                             std::numeric_limits<int>::max());
        if (!version)
        {
            return std::unexpected(version.error());
        }
        if (*version != kSupportedVersion)
        {
            return fail(kVersionKey, "unsupported version " + std::to_string(*version));
        }
        return root;
    }

    std::expected<const Json*, LoadError> requiredObject(const Json& object, const std::string& key,
                                                         const std::string& parent) const
    {
        if (!object.contains(key) || !object[key].is_object())
        {
            return fail(childPath(parent, key), "missing object");
        }
        return &object[key];
    }

    std::expected<const Json*, LoadError> requiredArray(const Json& object, const std::string& key,
                                                        const std::string& parent) const
    {
        if (!object.contains(key) || !object[key].is_array())
        {
            return fail(childPath(parent, key), "missing array");
        }
        return &object[key];
    }

    std::expected<const Json*, LoadError> objectAt(const Json& array, const std::size_t index,
                                                   const std::string& parent) const
    {
        if (!array[index].is_object())
        {
            return fail(itemPath(parent, index), "expected an object");
        }
        return &array[index];
    }

    std::expected<std::string, LoadError> requiredString(const Json& object, const std::string& key,
                                                         const std::string& parent) const
    {
        if (!object.contains(key) || !object[key].is_string())
        {
            return fail(childPath(parent, key), "missing string");
        }
        return object[key].get<std::string>();
    }

    std::expected<int, LoadError> requiredInteger(const Json& object, const std::string& key,
                                                  const std::string& parent, const int min,
                                                  const int max) const
    {
        if (!object.contains(key))
        {
            return fail(childPath(parent, key), "missing integer");
        }
        return integer(object[key], childPath(parent, key), min, max);
    }

    std::expected<std::vector<int>, LoadError> integerList(const Json& object, const std::string& key,
                                                           const std::string& parent, const int min,
                                                           const int max) const
    {
        const auto array = requiredArray(object, key, parent);
        if (!array)
        {
            return std::unexpected(array.error());
        }
        const auto path = childPath(parent, key);
        std::vector<int> result;
        for (std::size_t i = 0; i < (*array)->size(); ++i)
        {
            const auto value = integer((**array)[i], itemPath(path, i), min, max);
            if (!value)
            {
                return std::unexpected(value.error());
            }
            result.push_back(*value);
        }
        return result;
    }

    std::expected<std::vector<std::string>, LoadError> stringList(const Json& object, const std::string& key,
                                                                  const std::string& parent) const
    {
        const auto path = childPath(parent, key);
        std::vector<std::string> result;
        if (!object.contains(key))
        {
            return result;
        }
        if (!object[key].is_array())
        {
            return fail(path, "expected an array of strings");
        }
        for (std::size_t i = 0; i < object[key].size(); ++i)
        {
            if (!object[key][i].is_string())
            {
                return fail(itemPath(path, i), "expected a string");
            }
            result.push_back(object[key][i].get<std::string>());
        }
        return result;
    }

    std::expected<std::vector<Interval>, LoadError> formula(const Json& object,
                                                            const std::string& parent) const
    {
        const auto path = childPath(parent, kFormulaKey);
        if (!object.contains(kFormulaKey) || !object[kFormulaKey].is_array() || object[kFormulaKey].empty())
        {
            return fail(path, "missing formula");
        }

        std::vector<Interval> intervals;
        for (std::size_t i = 0; i < object[kFormulaKey].size(); ++i)
        {
            const auto tokenPath = itemPath(path, i);
            const auto& item = object[kFormulaKey][i];
            if (!item.is_string())
            {
                return fail(tokenPath, "expected a formula token");
            }
            const auto interval = parseInterval(item.get<std::string>());
            if (!interval)
            {
                return fail(tokenPath, "invalid formula token \"" + item.get<std::string>() + "\"");
            }
            if (std::ranges::find(intervals, *interval) != intervals.end())
            {
                return fail(tokenPath, "duplicate formula token");
            }
            intervals.push_back(*interval);
        }

        if (std::ranges::find(intervals, kPerfectUnison) == intervals.end())
        {
            return fail(path, "formula must contain the root \"1\"");
        }

        std::ranges::sort(intervals);
        return intervals;
    }

    std::expected<bool, LoadError> requiredBoolean(const Json& object, const std::string& key,
                                                   const std::string& parent) const
    {
        if (!object.contains(key) || !object[key].is_boolean())
        {
            return fail(childPath(parent, key), "missing boolean");
        }
        return object[key].get<bool>();
    }

    std::expected<bool, LoadError> optionalBoolean(const Json& object, const std::string& key,
                                                   const std::string& parent) const
    {
        if (!object.contains(key))
        {
            return false;
        }
        if (!object[key].is_boolean())
        {
            return fail(childPath(parent, key), "must be a boolean");
        }
        return object[key].get<bool>();
    }

    std::expected<int, LoadError> optionalInteger(const Json& object, const std::string& key,
                                                  const std::string& parent, int defaultValue) const
    {
        if (!object.contains(key))
        {
            return defaultValue;
        }
        return integer(object[key], childPath(parent, key), std::numeric_limits<int>::min(),
                       std::numeric_limits<int>::max());
    }

    std::expected<std::string, LoadError> optionalString(const Json& object, const std::string& key,
                                                         const std::string& parent) const
    {
        if (!object.contains(key))
        {
            return std::string();
        }
        if (!object[key].is_string())
        {
            return fail(childPath(parent, key), "must be a string");
        }
        return object[key].get<std::string>();
    }

  private:
    static std::string childPath(const std::string& parent, const std::string& key)
    {
        return parent.empty() ? key : parent + "." + key;
    }

    std::expected<int, LoadError> integer(const Json& value, const std::string& path, const int min,
                                          const int max) const
    {
        const auto inRange = [&](const auto number)
        { return std::cmp_greater_equal(number, min) && std::cmp_less_equal(number, max); };
        if (!value.is_number_integer() || !(value.is_number_unsigned() ? inRange(value.get<std::uint64_t>())
                                                                       : inRange(value.get<std::int64_t>())))
        {
            return fail(path,
                        "must be an integer from " + std::to_string(min) + " to " + std::to_string(max));
        }
        return value.get<int>();
    }

    std::string document_;
};

template <typename ReadEntry>
std::expected<void, LoadError> forEachEntry(const Reader& reader, const std::string_view text,
                                            const std::string_view format, const std::string& arrayKey,
                                            const ReadEntry& readEntry)
{
    const auto root = reader.parse(text, format);
    if (!root)
    {
        return std::unexpected(root.error());
    }
    const auto entries = reader.requiredArray(*root, arrayKey, "");
    if (!entries)
    {
        return std::unexpected(entries.error());
    }

    for (std::size_t index = 0; index < (*entries)->size(); ++index)
    {
        const auto object = reader.objectAt(**entries, index, arrayKey);
        if (!object)
        {
            return std::unexpected(object.error());
        }
        if (const std::expected<void, LoadError> read =
                readEntry(**object, Reader::itemPath(arrayKey, index));
            !read)
        {
            return read;
        }
    }
    return {};
}

template <typename Entry, typename ReadEntry>
std::expected<std::vector<Entry>, LoadError>
loadEntries(const Reader& reader, const std::string_view text, const std::string_view format,
            const std::string& arrayKey, const ReadEntry& readEntry)
{
    std::vector<Entry> result;
    std::set<std::string> ids;
    const auto loaded =
        forEachEntry(reader, text, format, arrayKey,
                     [&](const Json& object, const std::string& path) -> std::expected<void, LoadError>
                     {
                         auto id = reader.requiredString(object, "id", path);
                         if (!id)
                         {
                             return std::unexpected(id.error());
                         }
                         if (!ids.insert(*id).second)
                         {
                             return reader.fail(path + ".id", "duplicate id \"" + *id + "\"");
                         }

                         auto entry = readEntry(reader, object, path, *std::move(id));
                         if (!entry)
                         {
                             return std::unexpected(entry.error());
                         }
                         result.push_back(*std::move(entry));
                         return {};
                     });
    if (!loaded)
    {
        return std::unexpected(loaded.error());
    }
    return result;
}

inline std::expected<std::string, LoadError> readFile(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        return std::unexpected(
            LoadError{.document = path.string(), .path = "$", .message = "cannot read file"});
    }
    std::ostringstream contents;
    contents << stream.rdbuf();
    return contents.str();
}

} // namespace guitarcomposer::theory::detail
