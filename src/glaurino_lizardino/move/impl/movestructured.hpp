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

#ifndef MOVESTRUCTURED_HPP
#define MOVESTRUCTURED_HPP

#include "../../../piece.h"
#include "../imove.h"
#include <iostream>

namespace Glaurung {

class MoveStructured : public IMove
{
public:
    virtual ~MoveStructured() = default;

    virtual std::unique_ptr<IMove> Clone() const override
    {
        return std::unique_ptr<IMove>(new MoveStructured(*this));
    }

    Square move_to() const override { return squareTo_; }

    Square move_from() const override { return squareFrom_; }

    PieceType move_promotion() const override { return promotionPiece_; }

    bool move_is_ep() const override { return isEp_; }

    bool move_is_castle() const override { return isCastle_; }

    bool move_is_short_castle() const override { return isCastle_ && (move_to() > move_from()); }

    bool move_is_long_castle() const override { return isCastle_ && (move_to() < move_from()); }

    bool move_is_none() const override { return isNone; }

    bool move_is_null() const override { return isNull; }

private:
    Square squareFrom_{SQ_NONE};
    Square squareTo_{SQ_NONE};
    PieceType promotionPiece_{NO_PIECE_TYPE};
    bool isNone{false};
    bool isNull{false};
    bool isPromotion_{false};
    bool isEp_{false};
    bool isCastle_{false};

    MoveStructured() = delete;

    MoveStructured(const IMove::SPECIAL_MOVE special)
        : squareFrom_(SQ_NONE)
        , squareTo_(SQ_NONE)
        , promotionPiece_(NO_PIECE_TYPE)
        , isNone(special == SPECIAL_MOVE::MOVE_NONE)
        , isNull(special == SPECIAL_MOVE::MOVE_NULL)
        , isPromotion_(false)
        , isEp_(false)
        , isCastle_(false) {};

    //Promotion
    MoveStructured(const Square from, const Square to, const PieceType promotion)
        : squareFrom_(from)
        , squareTo_(to)
        , promotionPiece_(promotion)
        , isNone(false)
        , isNull(false)
        , isPromotion_(true)
        , isEp_(false)
        , isCastle_(false) {};

    MoveStructured(const Square from, const Square to, const IMove::MOVE_TYPE moveType)
        : squareFrom_(from)
        , squareTo_(to)
        , promotionPiece_(NO_PIECE_TYPE)
        , isNone(false)
        , isNull(false)
        , isPromotion_(false)
        , isEp_(moveType == IMove::MOVE_TYPE::EP)
        , isCastle_(moveType == IMove::MOVE_TYPE::CASTLE)
    {
        if (moveType == IMove::MOVE_TYPE::PROMOTION) {
            std::cerr << "Move() constructor called with promotion move type;" << std::endl
                      << "This is wrong call, use separate promotion constructor instead."
                      << std::endl;
        }
    };

    friend class MoveFactory;
};

} // namespace Glaurung

#endif // MOVESTRUCTURED_HPP
