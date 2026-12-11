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

class MoveStructured final : public IMove
{
public:
    virtual ~MoveStructured() = default;

    virtual std::unique_ptr<IMove> Clone() const override
    {
        return std::unique_ptr<IMove>(new MoveStructured(*this));
    }

    Square SquareTo() const override { return squareTo_; }

    Square SquareFrom() const override { return squareFrom_; }

    PieceType PromotionPieceType() const override { return promotionPiece_; }

    bool IsPromotion() const override { return isPromotion_; }

    bool IsEp() const override { return isEp_; }

    bool IsCastle() const override { return isCastle_; }

    bool IsShortCastle() const override { return isCastle_ && (squareTo_ > squareFrom_); }

    bool IsLongCastle() const override { return isCastle_ && (squareTo_ < squareFrom_); }

    bool IsNone() const override { return isNone_; }

    bool IsNull() const override { return isNull_; }

    virtual std::size_t SizeOf() const override { return sizeof(*this); }

private:
    const Square squareFrom_;
    const Square squareTo_;
    const PieceType promotionPiece_;
    const bool isNone_;
    const bool isNull_;
    const bool isPromotion_;
    const bool isEp_;
    const bool isCastle_;

    MoveStructured() = delete;

    MoveStructured(const IMove::SPECIAL_MOVE special)
        : squareFrom_(SQ_NONE)
        , squareTo_(SQ_NONE)
        , promotionPiece_(NO_PIECE_TYPE)
        , isNone_(special == SPECIAL_MOVE::MOVE_NONE)
        , isNull_(special == SPECIAL_MOVE::MOVE_NULL)
        , isPromotion_(false)
        , isEp_(false)
        , isCastle_(false)
    {
        assert(IsOk());
    };

    //Promotion
    MoveStructured(const Square from, const Square to, const PieceType promotion)
        : squareFrom_(from)
        , squareTo_(to)
        , promotionPiece_(promotion)
        , isNone_(false)
        , isNull_(false)
        , isPromotion_(true)
        , isEp_(false)
        , isCastle_(false)
    {
        assert(IsOk());
    };

    MoveStructured(const Square from, const Square to, const IMove::MOVE_TYPE moveType)
        : squareFrom_(from)
        , squareTo_(to)
        , promotionPiece_(NO_PIECE_TYPE)
        , isNone_(false)
        , isNull_(false)
        , isPromotion_(false)
        , isEp_(moveType == IMove::MOVE_TYPE::EP)
        , isCastle_(moveType == IMove::MOVE_TYPE::CASTLE)
    {
        if (moveType == IMove::MOVE_TYPE::PROMOTION) {
            std::cerr << "Move() constructor called with promotion move type;" << std::endl
                      << "This is wrong call, use separate promotion constructor instead."
                      << std::endl;
            std::abort();
        }
        assert(IsOk());
    };

    friend class MoveFactory;
};

} // namespace Glaurung

#endif // MOVESTRUCTURED_HPP
