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

#ifndef POSITIONHISTORYFACTORY_H
#define POSITIONHISTORYFACTORY_H

#include "ipositionhistory.h"
#include <memory>

namespace Glaurung {

class PositionHistoryFactory
{
public:
    enum class IMPL { ZOBRIST };

    static std::unique_ptr<IPositionHistory> Create(const IMPL impl = IMPL::ZOBRIST);
};

} // namespace Glaurung

#endif // POSITIONHISTORYFACTORY_H
