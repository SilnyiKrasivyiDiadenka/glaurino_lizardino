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

#ifndef SLIDINGATTACKSGENFACTORY_H
#define SLIDINGATTACKSGENFACTORY_H

#include "islidingattacksgen.h"
#include <memory>

namespace Glaurung {

class SlidingAttacksGenFactory
{
public:
    enum class IMPL { G22, G22_COMPACT_ROOK, G22_32BIT, SIMPLE, DEBUG };

    static std::unique_ptr<ISlidingAttacksGen> Create(const IMPL impl = IMPL::SIMPLE);
};

} // namespace Glaurung

#endif // SLIDINGATTACKSGENFACTORY_H
