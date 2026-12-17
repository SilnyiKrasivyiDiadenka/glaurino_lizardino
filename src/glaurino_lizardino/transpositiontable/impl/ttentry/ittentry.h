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

#ifndef ITTENTRY_H
#define ITTENTRY_H

#include "../../../../depth.h"
#include "../../../../value.h"
#include "../../../move/movefactory.h"
#include "../../../positionhash/ipositionhash.h"
#include <array>
#include <cstdint>

namespace Glaurung {

/// class of transposition table entries.
class ITTEntry
{
public:
    typedef std::array<std::byte, 16> packedData;

    struct TTEntryData
    {
        IPositionHash::Hash key{0};
        Value value{VALUE_NONE};
        ValueType valueType{ValueType::VALUE_TYPE_NONE};
        Depth depth{0};
        std::uint32_t movePacked{0};
        std::uint16_t generation{0};
    };

    virtual ~ITTEntry() = default;

    virtual packedData Pack(const TTEntryData &data) const = 0;

    virtual packedData Pack(const IPositionHash::Hash key,
                            const Value value,
                            const ValueType valueType,
                            const Depth depth,
                            const IMove &move,
                            const std::uint16_t generation) const
    {
        return Pack(TTEntryData{.key = key,
                                .value = value,
                                .valueType = valueType,
                                .depth = depth,
                                .movePacked = MovePack(move),
                                .generation = generation});
    }

    virtual TTEntryData Unpack(const packedData &data) const = 0;

    virtual std::unique_ptr<IMove> MoveUnpack(const std::uint32_t mVal) const
    {
        const moveBits moveStr{std::bit_cast<moveBits>(mVal)};
        const auto squareTo{static_cast<Square>(moveStr.squareTo)};
        const auto squareFrom{static_cast<Square>(moveStr.squareFrom)};
        const auto promotionPieceType{static_cast<PieceType>(moveStr.promotionPieceType)};
        const auto isEp{static_cast<bool>(moveStr.isEp)};
        const auto isCastle{static_cast<bool>(moveStr.isCastle)};

        if (squareTo == squareFrom) {
            return MoveFactory::CreateNone();
        } else if (promotionPieceType != 0) {
            return MoveFactory::CreatePromotion(squareFrom, squareTo, promotionPieceType);
        } else if (isEp) {
            return MoveFactory::CreateEp(squareFrom, squareTo);
        } else if (isCastle) {
            return MoveFactory::CreateCastle(squareFrom, squareTo);
        } else {
            return MoveFactory::Create(squareFrom, squareTo);
        }
    }

protected:
    struct moveBits
    {
        std::uint32_t squareTo : 6 {0};
        std::uint32_t squareFrom : 6 {0};
        std::uint32_t promotionPieceType : 3 {0};
        std::uint32_t isEp : 1 {0};
        std::uint32_t isCastle : 1 {0};
        std::uint32_t pad : 15 {0};
    };

    virtual std::uint32_t MovePack(const IMove &m) const
    {
        moveBits result{};
        result.squareTo = m.SquareTo();
        result.squareFrom = m.SquareFrom();
        result.promotionPieceType = m.PromotionPieceType();
        result.isEp = m.IsEp();
        result.isCastle = m.IsCastle();
        return std::bit_cast<std::uint32_t>(result);
    }
};

} // namespace Glaurung

#endif // ITTENTRY_H
