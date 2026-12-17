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

#ifndef PAWNINFOFACTORY_H
#define PAWNINFOFACTORY_H

#include "ipawninfo.h"
#include <memory>

namespace Glaurung {

class PawnInfoFactory
{
public:
    enum class IMPL { G22 };

    static std::unique_ptr<IPawnInfo> Create(const IPawnInfo::info &info,
                                             const IMPL impl = IMPL::G22);
};

} // namespace Glaurung

#endif // PAWNINFOFACTORY_H
