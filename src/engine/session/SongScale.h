// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Chord.h"
#include "engine/session/Session.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/scales/Scale.h"
#include "engine/theory/scales/ScaleFinder.h"

#include <optional>
#include <span>

namespace guitarcomposer::session
{

theory::ScaleInput scaleInputOf(std::span<const progression::Chord> chords, const theory::Catalogue& catalogue);

std::optional<theory::Scale> detectedScale(const theory::ScaleInput& input, const theory::Catalogue& catalogue);

std::optional<theory::Scale> songScale(const Session& session, const theory::Catalogue& catalogue);

} // namespace guitarcomposer::session
