/*
    glaurino_lizardino, a UCI chess playing engine.
    Copyright (C) 2026 SilnyiKrasivyiDiadenka

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.

    https://github.com/SilnyiKrasivyiDiadenka/glaurino_lizardino
*/

#ifndef IPOPBIT_H
#define IPOPBIT_H

#include "../../bitboard.h"

namespace Glaurung {

class IPopBit
{
public:
    virtual ~IPopBit() = default;

    /// first_1() finds the least significant nonzero bit in a nonzero bitboard.
    virtual constexpr Square first_1(const Bitboard &b) const = 0;

    /// pop_1st_bit() finds and clears the least significant nonzero bit in a
    /// nonzero bitboard.
    virtual constexpr Square pop_1st_bit(Bitboard &b) const = 0;
};

} // namespace Glaurung

#endif // IPOPBIT_H
