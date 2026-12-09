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

#include "positionhashfactory.h"
#include "impl/positionhashmaterialcounts.hpp"
#include "impl/positionhashpawnsset.hpp"
#include "impl/positionhashpolyglotzobrist.hpp"
#include "impl/positionhashzobrist.hpp"

namespace Glaurung {

std::unique_ptr<IPositionHash> PositionHashFactory::Create(const PositionHashFactory::IMPL impl)
{
    switch (impl) {
    case IMPL::POLYGLOT_ZOBRIST:
        return std::unique_ptr<IPositionHash>(new PositionHashPolyGlotZobrist());
    case IMPL::G22_ZOBRIST:
        return std::unique_ptr<IPositionHash>(new PositionHashZobrist());
    case IMPL::G22_PAWNS_SET:
        return std::unique_ptr<IPositionHash>(new PositionHashPawnsSet());
    case IMPL::G22_MATERIAL_COUNTS:
        return std::unique_ptr<IPositionHash>(new PositionHashMaterialCounts());
    }
    return nullptr;
}

} // namespace Glaurung
