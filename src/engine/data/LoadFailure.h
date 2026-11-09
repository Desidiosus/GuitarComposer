// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/data/LoadError.h"

#include <exception>
#include <string>
#include <utility>

namespace guitarcomposer::data
{

class LoadFailure : public std::exception
{
  public:
    explicit LoadFailure(LoadError error)
        : error_(std::move(error)), what_(error_.document + ": " + error_.path + ": " + error_.message)
    {
    }

    [[nodiscard]] const LoadError& error() const noexcept { return error_; }
    [[nodiscard]] const char* what() const noexcept override { return what_.c_str(); }

  private:
    LoadError error_;
    std::string what_;
};

} // namespace guitarcomposer::data
