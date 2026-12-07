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

#ifndef MOVEFACTORY_H
#define MOVEFACTORY_H

#include "imove.h"
#include <memory>

namespace Glaurung {

class MoveFactory
{
public:
    enum class IMPL { G22, STRUCTURED };

    static std::unique_ptr<IMove> Create(const Square from,
                                         const Square to,
                                         const IMPL impl = IMPL::STRUCTURED);

    static std::unique_ptr<IMove> CreatePromotion(const Square from,
                                                  const Square to,
                                                  const PieceType promotion,
                                                  const IMPL impl = IMPL::STRUCTURED);

    static std::unique_ptr<IMove> CreateCastle(const Square from,
                                               const Square to,
                                               const IMPL impl = IMPL::STRUCTURED);

    static std::unique_ptr<IMove> CreateEp(const Square from,
                                           const Square to,
                                           const IMPL impl = IMPL::STRUCTURED);

    static std::unique_ptr<IMove> CreateNone(const IMPL impl = IMPL::STRUCTURED);

    static std::unique_ptr<IMove> CreateNull(const IMPL impl = IMPL::STRUCTURED);
};

} // namespace Glaurung

#endif //MOVEFACTORY_H
