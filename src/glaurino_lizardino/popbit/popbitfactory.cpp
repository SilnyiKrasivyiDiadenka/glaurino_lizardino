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

#include "popbitfactory.h"
#include "impl/popbitfoldedbitscan.hpp"
#include "impl/popbitplainbitscan.hpp"
#include "impl/popbitstd.hpp"

namespace Glaurung {

std::unique_ptr<Glaurung::IPopBit> PopBitFactory::Create(const PopBitFactory::IMPL impl)
{
    switch (impl) {
    case IMPL::STD:
        return std::unique_ptr<IPopBit>(new PopBitStd());
    case IMPL::G22_FOLDED_BITSCAN:
        return std::unique_ptr<IPopBit>(new PopBitFoldedBitscan());
    case IMPL::G22_PLAIN_BITSCAN:
        return std::unique_ptr<IPopBit>(new PopBitPlainBitscan());
        break;
    }
    return nullptr;
}

} // namespace Glaurung
