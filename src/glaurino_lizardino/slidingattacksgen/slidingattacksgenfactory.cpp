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

#include "slidingattacksgenfactory.h"
#include "impl/slidingattacksgen.hpp"
#include "impl/slidingattacksgen32bit.hpp"
#include "impl/slidingattacksgencompactrook.hpp"
#include "impl/slidingattacksgensimple.hpp"
#include <vector>

namespace Glaurung {

namespace {

class SlidingAttacksGenDebug final : public ISlidingAttacksGen
{
    friend class SlidingAttacksGenFactory;

public:
    SlidingAttacksGenDebug() = default;
    virtual ~SlidingAttacksGenDebug() = default;

    Bitboard rook_attacks_bb(const Square s, const Bitboard blockers) const override
    {
        auto results = instances_ | std::views::transform([&s, &blockers](const auto &it) {
                           return it->rook_attacks_bb(s, blockers);
                       })
                       | std::ranges::to<std::vector<Bitboard>>();
        assert(results[0] == results[1]);
        assert(results[1] == results[2]);
        assert(results[2] == results[3]);
        return results[0];
    }

    Bitboard bishop_attacks_bb(const Square s, const Bitboard blockers) const override
    {
        auto results = instances_ | std::views::transform([&s, &blockers](const auto &it) {
                           return it->bishop_attacks_bb(s, blockers);
                       })
                       | std::ranges::to<std::vector<Bitboard>>();
        assert(results[0] == results[1]);
        assert(results[1] == results[2]);
        assert(results[2] == results[3]);
        return results[0];
    }

    Bitboard queen_attacks_bb(const Square s, const Bitboard blockers) const override
    {
        auto results = instances_ | std::views::transform([&s, &blockers](const auto &it) {
                           return it->queen_attacks_bb(s, blockers);
                       })
                       | std::ranges::to<std::vector<Bitboard>>();
        assert(results[0] == results[1]);
        assert(results[1] == results[2]);
        assert(results[2] == results[3]);
        return results[0];
    }

private:
    std::vector<std::unique_ptr<ISlidingAttacksGen>> instances_{[]() {
        std::vector<std::unique_ptr<ISlidingAttacksGen>> result;
        result.push_back(SlidingAttacksGenFactory::Create(SlidingAttacksGenFactory::IMPL::SIMPLE));
        result.push_back(SlidingAttacksGenFactory::Create(SlidingAttacksGenFactory::IMPL::G22));
        result.push_back(
            SlidingAttacksGenFactory::Create(SlidingAttacksGenFactory::IMPL::G22_32BIT));
        result.push_back(
            SlidingAttacksGenFactory::Create(SlidingAttacksGenFactory::IMPL::G22_COMPACT_ROOK));
        return result;
    }()};
};

} // namespace

std::unique_ptr<ISlidingAttacksGen> SlidingAttacksGenFactory::Create(const IMPL impl)
{
    switch (impl) {
    case IMPL::G22:
        return std::unique_ptr<ISlidingAttacksGen>(new SlidingAttacksGen());
    case IMPL::G22_COMPACT_ROOK:
        return std::unique_ptr<ISlidingAttacksGen>(new SlidingAttacksGenCompactRook());
    case IMPL::G22_32BIT:
        return std::unique_ptr<ISlidingAttacksGen>(new SlidingAttacksGen32Bit());
    case IMPL::SIMPLE:
        return std::unique_ptr<ISlidingAttacksGen>(new SlidingAttacksGenSimple());
    case IMPL::DEBUG:
        return std::unique_ptr<ISlidingAttacksGen>(new SlidingAttacksGenDebug());
    }
    return nullptr;
}

} // namespace Glaurung
