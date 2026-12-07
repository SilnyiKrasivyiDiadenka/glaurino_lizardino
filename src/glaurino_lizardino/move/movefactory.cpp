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

#include "movefactory.h"
#include "impl/move.hpp"
#include "impl/movestructured.hpp"

namespace Glaurung {

std::unique_ptr<IMove> MoveFactory::Create(const Square from,
                                           const Square to,
                                           const MoveFactory::IMPL impl)
{
    switch (impl) {
    case IMPL::G22:
        return std::unique_ptr<IMove>(new Move(from, to, IMove::MOVE_TYPE::NORMAL));
    case IMPL::STRUCTURED:
        return std::unique_ptr<IMove>(new MoveStructured(from, to, IMove::MOVE_TYPE::NORMAL));
    }
    return nullptr;
}

std::unique_ptr<IMove> MoveFactory::CreatePromotion(const Square from,
                                                    const Square to,
                                                    const PieceType promotion,
                                                    const MoveFactory::IMPL impl)
{
    assert(promotion >= KNIGHT);
    assert(promotion <= QUEEN);
    switch (impl) {
    case IMPL::G22:
        return std::unique_ptr<IMove>(new Move(from, to, promotion));
    case IMPL::STRUCTURED:
        return std::unique_ptr<IMove>(new MoveStructured(from, to, promotion));
    }
    return nullptr;
}

std::unique_ptr<IMove> MoveFactory::CreateCastle(const Square from,
                                                 const Square to,
                                                 const MoveFactory::IMPL impl)
{
    switch (impl) {
    case IMPL::G22:
        return std::unique_ptr<IMove>(new Move(from, to, IMove::MOVE_TYPE::CASTLE));
    case IMPL::STRUCTURED:
        return std::unique_ptr<IMove>(new MoveStructured(from, to, IMove::MOVE_TYPE::CASTLE));
    }
    return nullptr;
}

std::unique_ptr<IMove> MoveFactory::CreateEp(const Square from,
                                             const Square to,
                                             const MoveFactory::IMPL impl)
{
    switch (impl) {
    case IMPL::G22:
        return std::unique_ptr<IMove>(new Move(from, to, IMove::MOVE_TYPE::EP));
    case IMPL::STRUCTURED:
        return std::unique_ptr<IMove>(new MoveStructured(from, to, IMove::MOVE_TYPE::EP));
    }
    return nullptr;
}

std::unique_ptr<IMove> MoveFactory::CreateNone(const IMPL impl)
{
    switch (impl) {
    case IMPL::G22:
        return std::unique_ptr<IMove>(new Move(IMove::SPECIAL_MOVE::MOVE_NONE));
    case IMPL::STRUCTURED:
        return std::unique_ptr<IMove>(new MoveStructured(IMove::SPECIAL_MOVE::MOVE_NONE));
    }
    return nullptr;
}

std::unique_ptr<IMove> MoveFactory::CreateNull(const IMPL impl)
{
    switch (impl) {
    case IMPL::G22:
        return std::unique_ptr<IMove>(new Move(IMove::SPECIAL_MOVE::MOVE_NULL));
    case IMPL::STRUCTURED:
        return std::unique_ptr<IMove>(new MoveStructured(IMove::SPECIAL_MOVE::MOVE_NULL));
    }
    return nullptr;
}

} // namespace Glaurung
