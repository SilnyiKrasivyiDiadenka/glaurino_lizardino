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

#ifndef POSITIONFACTORY_H
#define POSITIONFACTORY_H

#include "iposition.h"
#include <memory>

namespace Glaurung {

class PositionFactory
{
public:
    enum class IMPL { G22 };

    static std::unique_ptr<IPosition> Create(const IPosition::rawData &pos,
                                             const IMPL impl = IMPL::G22);
};

} // namespace Glaurung

#endif // POSITIONFACTORY_H
