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

#ifndef POPCOUNTLOOP_HPP
#define POPCOUNTLOOP_HPP

#include "../ipopcount.h"

namespace Glaurung {

class PopCountLoop : public IPopCount
{
public:
    virtual ~PopCountLoop() = default;

    constexpr std::uint8_t count_1s(const Bitboard &b) const override
    {
        std::uint8_t result{0};
        auto bTmp{b};
        while (bTmp) {
            ++result;
            bTmp &= bTmp - 1;
        }
        return result;
    }

    constexpr std::uint8_t count_1s_max_15(const Bitboard &b) const override { return count_1s(b); }

private:
    PopCountLoop() = default;

    friend class PopCountFactory;
};

} // namespace Glaurung

#endif // POPCOUNTLOOP_HPP
