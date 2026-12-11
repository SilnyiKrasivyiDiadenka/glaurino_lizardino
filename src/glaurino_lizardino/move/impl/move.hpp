/*
  Glaurung, a UCI chess playing engine.
  Copyright (C) 2004-2008 Tord Romstad

  Glaurung is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.
  
  Glaurung is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.
  
  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef MOVE_HPP
#define MOVE_HPP

#include "../../../piece.h"
#include "../imove.h"
#include <cstdint>
#include <iostream>

namespace Glaurung {

class Move final : public IMove
{
public:
    virtual ~Move() = default;

    virtual std::unique_ptr<IMove> Clone() const override
    {
        return std::unique_ptr<IMove>(new Move(*this));
    }

    Square SquareTo() const override
    {
        return static_cast<Square>((m_ & BITMASK_TO_) >> SHIFT_TO_);
    }

    Square SquareFrom() const override
    {
        return static_cast<Square>(((m_ & BITMASK_FROM_) >> SHIFT_FROM_));
    }

    PieceType PromotionPieceType() const override
    {
        return static_cast<PieceType>((m_ & BITMASK_PROMOTION_) >> SHIFT_PROMOTION_);
    }

    bool IsPromotion() const override { return (m_ & BITMASK_PROMOTION_) != 0; }

    bool IsEp() const override { return static_cast<bool>((m_ & BITMASK_EP_) >> SHIFT_EP_); }

    bool IsCastle() const override
    {
        return static_cast<bool>((m_ & BITMASK_CASTLE_) >> SHIFT_CASTLE_);
    }

    bool IsShortCastle() const override { return IsCastle() && (SquareTo() > SquareFrom()); }

    bool IsLongCastle() const override { return IsCastle() && (SquareTo() < SquareFrom()); }

    bool IsNone() const override { return m_ == MOVE_NONE_; }

    bool IsNull() const override { return m_ == MOVE_NULL_; }

    virtual std::size_t SizeOf() const override { return sizeof(*this); }

private:
    const std::uint32_t m_;

    static constexpr std::uint32_t BITMASK_TO_{0b0000'0000'0000'0011'1111};
    static constexpr std::uint32_t BITMASK_FROM_{0b0000'0000'1111'1100'0000};
    static constexpr std::uint32_t BITMASK_PROMOTION_{0b0000'0111'0000'0000'0000};
    static constexpr std::uint32_t BITMASK_EP_{0b0000'1000'0000'0000'0000};
    static constexpr std::uint32_t BITMASK_CASTLE_{0b0001'0000'0000'0000'0000};

    static constexpr std::uint32_t SHIFT_TO_{std::countr_zero(BITMASK_TO_)};               // 0
    static constexpr std::uint32_t SHIFT_FROM_{std::countr_zero(BITMASK_FROM_)};           // 6
    static constexpr std::uint32_t SHIFT_PROMOTION_{std::countr_zero(BITMASK_PROMOTION_)}; // 12
    static constexpr std::uint32_t SHIFT_EP_{std::countr_zero(BITMASK_EP_)};               // 15
    static constexpr std::uint32_t SHIFT_CASTLE_{std::countr_zero(BITMASK_CASTLE_)};       // 16

    static constexpr std::uint32_t MOVE_NONE_{0};
    static constexpr std::uint32_t MOVE_NULL_{0b0000'0000'0000'0100'0001};

    Move() = delete;

    Move(const IMove::SPECIAL_MOVE special)
        : m_([&special]() {
            switch (special) {
            case SPECIAL_MOVE::MOVE_NONE:
                return MOVE_NONE_;
            case IMove::SPECIAL_MOVE::MOVE_NULL:
                return MOVE_NULL_;
            }
            return 0u;
        }())
    {
        assert(IsOk());
    };

    //Promotion
    Move(const Square from, const Square to, const PieceType promotion)
        : m_(std::uint32_t(to & BITMASK_TO_)
             | ((std::uint32_t(from) << SHIFT_FROM_) & BITMASK_FROM_)
             | ((std::uint32_t(promotion) << SHIFT_PROMOTION_) & BITMASK_PROMOTION_))
    {
        assert(IsOk());
    }

    Move(const Square from, const Square to, const IMove::MOVE_TYPE moveType)
        : m_([&from, &to, &moveType]() {
            switch (moveType) {
            case IMove::MOVE_TYPE::NORMAL:
                return std::uint32_t(to & BITMASK_TO_)
                       | ((std::uint32_t(from) << SHIFT_FROM_) & BITMASK_FROM_);
            case IMove::MOVE_TYPE::PROMOTION:
                std::cerr << "Move() constructor called with promotion move type;" << std::endl
                          << "This is wrong call, use separate promotion constructor instead."
                          << std::endl;
                std::abort();
                return MOVE_NONE_;
            case IMove::MOVE_TYPE::EP:
                return std::uint32_t(to & BITMASK_TO_)
                       | ((std::uint32_t(from) << SHIFT_FROM_) & BITMASK_FROM_) | (1 << SHIFT_EP_);
            case IMove::MOVE_TYPE::CASTLE:
                return std::uint32_t(to & BITMASK_TO_)
                       | ((std::uint32_t(from) << SHIFT_FROM_) & BITMASK_FROM_)
                       | (1 << SHIFT_CASTLE_);
            }
            std::cerr << "Move() constructor end of non-void lambda" << std::endl;
            std::abort();
            return MOVE_NONE_;
        }())
    {
        assert(IsOk());
    }

    friend class MoveFactory;
};

} // namespace Glaurung

#endif // MOVE_HPP
