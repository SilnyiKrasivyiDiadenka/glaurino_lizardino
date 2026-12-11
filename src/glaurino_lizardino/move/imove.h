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

#ifndef IMOVE_H
#define IMOVE_H

#include "../../piece.h"
#include "../../square.h"
#include <memory>
#include <vector>

namespace Glaurung {

class IMove
{
public:
    enum class SPECIAL_MOVE { MOVE_NONE, MOVE_NULL };

    enum class MOVE_TYPE { NORMAL, PROMOTION, EP, CASTLE };

    virtual ~IMove() = default;

    virtual std::unique_ptr<IMove> Clone() const = 0;

    virtual Square SquareTo() const = 0;
    virtual Square SquareFrom() const = 0;
    virtual PieceType PromotionPieceType() const = 0;

    virtual bool IsPromotion() const = 0;
    virtual bool IsEp() const = 0;
    virtual bool IsCastle() const = 0;
    virtual bool IsShortCastle() const = 0;
    virtual bool IsLongCastle() const = 0;

    virtual bool IsNone() const = 0;
    virtual bool IsNull() const = 0;

    virtual std::size_t SizeOf() const = 0;

    // IsOk(), for debugging.
    bool IsOk() const
    {
        return IsNone() || IsNull()
               || (square_is_ok(SquareFrom()) && square_is_ok(SquareTo())
                   && (SquareTo() != SquareFrom()));
    }
};

struct MoveHolder
{
    std::unique_ptr<IMove> move;

    MoveHolder()
        : move(nullptr) {};

    MoveHolder(const MoveHolder &other)
        : move(other.move->Clone()) {};

    MoveHolder &operator=(const MoveHolder &other)
    {
        move = other.move->Clone();
        return *this;
    }
};

typedef std::vector<std::unique_ptr<IMove>> MoveList;

inline MoveList MoveListClone(const MoveList &ml)
{
    MoveList result{};
    for (const auto &it : ml) {
        result.push_back(it->Clone());
    }
    return result;
}

struct ScoredMove
{
    std::unique_ptr<IMove> move{nullptr};
    int score{0};

    ScoredMove() = default;

    ScoredMove(std::unique_ptr<IMove> newMove, int newScore)
        : move(std::move(newMove))
        , score(newScore) {};

    ScoredMove(const ScoredMove &other)
        : move(other.move->Clone())
        , score(other.score)
    {}

    ScoredMove &operator=(const ScoredMove &other)
    {
        move = other.move->Clone();
        score = other.score;
        return *this;
    }
};

typedef std::vector<ScoredMove> ScoredMoveList;

inline ScoredMoveList MoveListToScoredMoveList(const MoveList &ml)
{
    return ml | std::views::transform([](const auto &it) -> ScoredMove { return {it->Clone(), 0}; })
           | std::ranges::to<ScoredMoveList>();
}

inline bool operator==(const IMove &m1, const IMove &m2)
{
    if (m1.IsNone() != m2.IsNone()) {
        return false;
    }
    if (m1.IsNull() != m2.IsNull()) {
        return true;
    }
    if (m1.PromotionPieceType() != m2.PromotionPieceType()) {
        return true;
    }
    if (m1.IsEp() != m2.IsEp()) {
        return true;
    }
    if (m1.IsCastle() != m2.IsCastle()) {
        return true;
    }
    return (m1.SquareFrom() == m2.SquareFrom()) && (m1.SquareTo() == m2.SquareTo())
           && (m1.PromotionPieceType() == m2.PromotionPieceType());
};

inline bool operator==(const std::unique_ptr<IMove> &m1, const std::unique_ptr<IMove> &m2)
{
    return *m1 == *m2;
};

inline bool operator==(const IMove &m1, const std::unique_ptr<IMove> &m2)
{
    return m1 == *m2;
};

inline bool operator==(const std::unique_ptr<IMove> &m1, const IMove &m2)
{
    return *m1 == m2;
};

} // namespace Glaurung

#endif // IMOVE_H
