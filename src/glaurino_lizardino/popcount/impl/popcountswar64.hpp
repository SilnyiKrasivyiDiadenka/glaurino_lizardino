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

#ifndef POPCOUNTSWAR64_HPP
#define POPCOUNTSWAR64_HPP

#include "../ipopcount.h"

namespace Glaurung {

class PopCountSwar64 : public IPopCount
{
public:
    virtual ~PopCountSwar64() = default;

    constexpr std::uint8_t count_1s(const Bitboard &b) const override
    {
        std::uint64_t result{b};
        result -= ((result >> 1) & 0x5555555555555555ULL);
        result = ((result >> 2) & 0x3333333333333333ULL) + (result & 0x3333333333333333ULL);
        result = ((result >> 4) + result) & 0x0F0F0F0F0F0F0F0FULL;
        result *= 0x0101010101010101ULL;
        return result >> 56;
    }

    constexpr std::uint8_t count_1s_max_15(const Bitboard &b) const override
    {
        std::uint64_t result{b};
        result -= (result >> 1) & 0x5555555555555555ULL;
        result = ((result >> 2) & 0x3333333333333333ULL) + (result & 0x3333333333333333ULL);
        result *= 0x1111111111111111ULL;
        return result >> 60;
    }

private:
    PopCountSwar64() = default;

    friend class PopCountFactory;
};

} // namespace Glaurung

#endif // POPCOUNTSWAR64_HPP
