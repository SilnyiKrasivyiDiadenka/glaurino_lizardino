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

#ifndef POSITIONHASHZOBRIST_HPP
#define POSITIONHASHZOBRIST_HPP

#include "../../genrand/genrandfactory.h"
#include "../ipositionhash.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <ranges>

namespace Glaurung {

class PositionHashZobrist : public IPositionHash
{
    friend class PositionHashFactory;

public:
    virtual ~PositionHashZobrist() = default;

    std::unique_ptr<IPositionHash> Clone() const override
    {
        return std::unique_ptr<IPositionHash>(new PositionHashZobrist(*this));
    }

    IPositionHash::Hash ComputeHash(const IPosition &pos) const override
    {
        IPositionHash::Hash result{0};

        for (const auto s : GetAllSquaresRange()) {
            if (pos.square_is_occupied(s)) {
                result ^= zobrist_[std::to_underlying(pos.color_of_piece_on(s))]
                                  [pos.type_of_piece_on(s)][s];
            }
        }

        if (pos.ep_square() != Square::SQ_NONE) {
            result ^= zobEp_[pos.ep_square()];
        }

        result ^= zobCastle_[pos.castle_rights()];

        if (pos.side_to_move() == Color::BLACK) {
            result ^= zobSideToMove_;
        }

        return result;
    }

protected:
    PositionHashZobrist() = default;

    const std::array<std::array<std::array<std::uint64_t, 64>, 8>, 2> zobrist_{[]() {
        std::array<std::array<std::array<std::uint64_t, 64>, 8>, 2> result{};
        auto genRand = GenRandFactory::Create();
        std::ranges::for_each(result | std::views::join | std::views::join,
                              [&genRand](auto &it) { it = genRand->genrand_uint64(); });
        return result;
    }()};

private:
    const std::array<std::uint64_t, 16> zobCastle_{[]() {
        std::array<std::uint64_t, 16> result{};
        auto genRand = GenRandFactory::Create();
        std::ranges::for_each(result, [&genRand](auto &it) { it = genRand->genrand_uint64(); });
        return result;
    }()};

    const std::array<std::uint64_t, 64> zobEp_{[]() {
        std::array<std::uint64_t, 64> result{};
        auto genRand = GenRandFactory::Create();
        std::ranges::for_each(result, [&genRand](auto &it) { it = genRand->genrand_uint64(); });
        return result;
    }()};

    const std::uint64_t zobSideToMove_{[]() {
        auto genRand = GenRandFactory::Create();
        return genRand->genrand_uint64();
    }()};
};

} // namespace Glaurung

#endif // POSITIONHASHZOBRIST_HPP
