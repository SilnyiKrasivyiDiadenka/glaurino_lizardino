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

/*
  The code in this file is based on the opening book code in PolyGlot
  by Fabien Letouzey.  PolyGlot is available under the GNU General
  Public License, and can be downloaded from http://wbec-ridderkerk.nl
*/

#ifndef POLYGLOTBASE_HPP
#define POLYGLOTBASE_HPP

#include "../../../piece.h"
#include "../../genrand/genrandfactory.h"
#include "../../move/movefactory.h"
#include <cstdint>
#include <iostream>

namespace Glaurung {

class PolyGlotBase
{
public:
    virtual ~PolyGlotBase() = default;

protected:
    struct BookEntry
    {
        std::uint64_t key;
        std::uint16_t move;
        std::uint16_t weight;
        std::uint32_t learn;
    };

    BookEntry SelectRandomByWeight(const std::vector<BookEntry> &entries) const
    {
        BookEntry result{};

        std::uintmax_t totalWeight{0};
        for (const auto &it : entries) {
            totalWeight += it.weight;
        }

        if (totalWeight > 0) {
            const auto randWeight{randGen_->genrand_uint64() % totalWeight};
            std::uintmax_t runningWeight{0};
            for (const auto &it : entries) {
                assert(it.weight > 0);
                runningWeight += it.weight;
                if (runningWeight > randWeight) {
                    result = it;
                    break;
                }
            }
        }

        return result;
    }

    BookEntry FixEndianess(const BookEntry &entry) const
    {
        auto result{entry};
        if (std::endian::native != std::endian::big) {
            result.key = std::byteswap(result.key);
            result.move = std::byteswap(result.move);
            result.weight = std::byteswap(result.weight);
            result.learn = std::byteswap(result.learn);
        }
        return result;
    }

    std::unique_ptr<IMove> BookEntryToMove(const BookEntry &entry) const
    {
        const auto squareTo = static_cast<Square>(entry.move & 0b0000'0000'0011'1111);
        const auto squareFrom = static_cast<Square>((entry.move & 0b0000'1111'1100'0000) >> 6);
        const PieceType promotionPieceType{[&entry]() {
            const auto promotionRaw{
                static_cast<std::uint8_t>((entry.move & 0b0111'0000'0000'0000) >> 12)};
            switch (promotionRaw) {
            case 0:
                return NO_PIECE_TYPE;
            case 1:
                return KNIGHT;
            case 2:
                return BISHOP;
            case 3:
                return ROOK;
            case 4:
                return QUEEN;
            default:
                std::cerr << "Book::MoveFromEntry() invalid promotion piece type '" << promotionRaw
                          << "'" << std::endl;
                std::abort();
            }
        }()};

        if (promotionPieceType == NO_PIECE_TYPE) {
            return MoveFactory::Create(squareFrom, squareTo);
        } else {
            return MoveFactory::CreatePromotion(squareFrom, squareTo, promotionPieceType);
        }
    }

private:
    std::unique_ptr<IGenRand> randGen_{GenRandFactory::Create()};
};

} // namespace Glaurung

#endif // BOOKPOLYGLOT_HPP
