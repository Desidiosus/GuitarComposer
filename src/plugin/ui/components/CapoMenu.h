// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/ValueMenu.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

class CapoMenu final : public ValueMenu<std::int32_t>
{
  public:
    void setCapo(std::int32_t capo, std::int32_t highestCapo);

  private:
    void setCapoItems(std::int32_t highestCapo);
};

} // namespace guitarcomposer::plugin
