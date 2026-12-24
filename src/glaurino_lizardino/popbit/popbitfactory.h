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

#ifndef POPBITFACTORY_H
#define POPBITFACTORY_H

#include "ipopbit.h"
#include <memory>

namespace Glaurung {

class PopBitFactory
{
public:
    enum class IMPL { STD, G22_FOLDED_BITSCAN, G22_PLAIN_BITSCAN, DEBUG };

    static std::unique_ptr<IPopBit> Create(const IMPL impl = IMPL::STD);
};

} // namespace Glaurung

#endif //POPBITFACTORY_H
