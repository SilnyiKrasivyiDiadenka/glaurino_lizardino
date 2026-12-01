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

#ifndef POPBITPLAINBITSCAN_HPP
#define POPBITPLAINBITSCAN_HPP

#include "../ipopbit.h"
#include <array>

namespace Glaurung {

class PopBitPlainBitscan : public IPopBit
{
public:
    virtual ~PopBitPlainBitscan() = default;

    virtual constexpr Square first_1(const Bitboard &b) const override
    {
        return Square(s_magicBitTable_[((b & -b) * s_magicConstant_) >> 58]);
    }

    virtual constexpr Square pop_1st_bit(Bitboard &b) const override
    {
        const std::uint64_t bb{b};
        b &= (b - 1);
        return Square(s_magicBitTable_[((bb & -bb) * s_magicConstant_) >> 58]);
    }

private:
    static constexpr std::uint64_t s_magicConstant_{0x218a392cd3d5dbfULL};

    static constexpr std::array<int, 64> s_magicBitTable_ = {0,  1,  2,  7,  3,  13, 8,  19, 4,  25,
                                                             14, 28, 9,  34, 20, 40, 5,  17, 26, 38,
                                                             15, 46, 29, 48, 10, 31, 35, 54, 21, 50,
                                                             41, 57, 63, 6,  12, 18, 24, 27, 33, 39,
                                                             16, 37, 45, 47, 30, 53, 49, 56, 62, 11,
                                                             23, 32, 36, 44, 52, 55, 61, 22, 43, 51,
                                                             60, 42, 59, 58};

    PopBitPlainBitscan() = default;

    friend class PopBitFactory;
};

} // namespace Glaurung

#endif // POPBITPLAINBITSCAN_HPP
