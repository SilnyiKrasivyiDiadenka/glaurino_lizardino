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

#ifndef PAWNINFO_HPP
#define PAWNINFO_HPP

#include "../ipawninfo.h"

namespace Glaurung {

class PawnInfo final : public IPawnInfo
{
    friend class PawnInfoFactory;

public:
    virtual ~PawnInfo() = default;

    Value mg_value() const override { return info_.mgValue; }

    Value eg_value() const override { return info_.egValue; }

    Value kingside_storm_value(const Color c) const override
    {
        return info_.ksStormValue[std::to_underlying(c)];
    }

    Value queenside_storm_value(const Color c) const override
    {
        return info_.qsStormValue[std::to_underlying(c)];
    }

    Bitboard passed_pawns() const override { return info_.passedPawns; }

    bool file_is_half_open(const Color c, const File f) const override
    {
        return (info_.halfOpenFiles[std::to_underlying(c)] & (1 << int(f)));
    }

    bool has_open_file_to_left(const Color c, const File f) const override
    {
        return info_.halfOpenFiles[std::to_underlying(c)] & ((1 << int(f)) - 1);
    }

    bool has_open_file_to_right(const Color c, const File f) const override
    {
        return info_.halfOpenFiles[std::to_underlying(c)] & ~((1 << int(f + 1)) - 1);
    }

private:
    IPawnInfo::info info_;

    PawnInfo(const IPawnInfo::info &info)
        : info_(info)
    {}
};

} // namespace Glaurung

#endif // PAWNINFO_HPP
