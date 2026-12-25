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

#ifndef POPCOUNTSTD_HPP
#define POPCOUNTSTD_HPP

#include "../ipopcount.h"
#include <bit>

namespace Glaurung {

class PopCountStd : public IPopCount
{
public:
    virtual ~PopCountStd() = default;

    constexpr std::uint8_t count_1s(const Bitboard &b) const override { return std::popcount(b); }

    constexpr std::uint8_t count_1s_max_15(const Bitboard &b) const override
    {
        return std::popcount(b);
    }

private:
    PopCountStd() = default;

    friend class PopCountFactory;
};

} // namespace Glaurung

#endif // POPCOUNTSTD_HPP
