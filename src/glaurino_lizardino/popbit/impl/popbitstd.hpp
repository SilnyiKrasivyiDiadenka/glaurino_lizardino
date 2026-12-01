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

#ifndef POPBITSTD_HPP
#define POPBITSTD_HPP

#include "../ipopbit.h"

namespace Glaurung {

class PopBitStd : public IPopBit
{
public:
    virtual ~PopBitStd() = default;

    constexpr Square first_1(const Bitboard &b) const override
    {
        return static_cast<Square>(std::countr_zero(b));
    }

    constexpr Square pop_1st_bit(Bitboard &b) const override
    {
        const Square result = static_cast<Square>(std::countr_zero(b));
        b &= (b - 1);
        return result;
    }

private:
    PopBitStd() = default;

    friend class PopBitFactory;
};

} // namespace Glaurung

#endif // POPBITSTD_HPP
