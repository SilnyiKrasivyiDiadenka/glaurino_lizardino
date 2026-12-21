/*
  Glaurung, a UCI chess playing engine.
  Copyright (C) 2004-2008 Tord Romstad

  Glaurung is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.
  
  Glaurung is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.
  
  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef IGAMEPHASE_H
#define IGAMEPHASE_H

#include "../../glaurino_lizardino/position/iposition.h"
#include <cstdint>

namespace Glaurung {

class IGamePhase
{
public:
    typedef std::uint8_t phase;

    static constexpr phase PHASE_ENDGAME{0};
    static constexpr phase PHASE_MIDGAME{128};

    virtual ~IGamePhase() = default;

    virtual phase GetGamePhase(const IPosition &pos) = 0;
};

} // namespace Glaurung

#endif // IGAMEPHASE_H
