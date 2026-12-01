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

#ifndef POPBITFOLDEDBITSCAN_HPP
#define POPBITFOLDEDBITSCAN_HPP

#include "../ipopbit.h"
#include <array>

namespace Glaurung {

class PopBitFoldedBitscan : public IPopBit
{
public:
    virtual ~PopBitFoldedBitscan() = default;

    virtual constexpr Square first_1(const Bitboard &b) const override
    {
        Bitboard bTmp{b};
        bTmp ^= (bTmp - 1);
        const std::uint32_t fold = static_cast<std::uint32_t>(bTmp)
                                   ^ static_cast<std::uint32_t>(bTmp >> 32);
        return Square(s_magicBitTable_[(fold * s_magicConstant_) >> 26]);
    }

    virtual constexpr Square pop_1st_bit(Bitboard &b) const override
    {
        const Bitboard bb = b ^ (b - 1);
        const std::uint32_t fold = static_cast<std::uint32_t>(bb)
                                   ^ static_cast<std::uint32_t>(bb >> 32);
        b &= (b - 1);
        return Square(s_magicBitTable_[(fold * s_magicConstant_) >> 26]);
    }

private:
    static constexpr std::uint32_t s_magicConstant_{0x783a9b23};

    static constexpr std::array<int, 64> s_magicBitTable_ = {63, 30, 3,  32, 25, 41, 22, 33, 15, 50,
                                                             42, 13, 11, 53, 19, 34, 61, 29, 2,  51,
                                                             21, 43, 45, 10, 18, 47, 1,  54, 9,  57,
                                                             0,  35, 62, 31, 40, 4,  49, 5,  52, 26,
                                                             60, 6,  23, 44, 46, 27, 56, 16, 7,  39,
                                                             48, 24, 59, 14, 12, 55, 38, 28, 58, 20,
                                                             37, 17, 36, 8};

    PopBitFoldedBitscan() = default;

    friend class PopBitFactory;
};

} // namespace Glaurung

#endif // POPBITFOLDEDBITSCAN_HPP
