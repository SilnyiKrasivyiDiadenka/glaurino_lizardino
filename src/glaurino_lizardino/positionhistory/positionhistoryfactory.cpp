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

#include "positionhistoryfactory.h"
#include "impl/positionhistory.hpp"

namespace Glaurung {

std::unique_ptr<Glaurung::IPositionHistory> PositionHistoryFactory::Create(
    const PositionHistoryFactory::IMPL impl)
{
    switch (impl) {
    case IMPL::ZOBRIST:
        return std::unique_ptr<IPositionHistory>(new PositionHistory());
    }
    return nullptr;
}

} // namespace Glaurung
