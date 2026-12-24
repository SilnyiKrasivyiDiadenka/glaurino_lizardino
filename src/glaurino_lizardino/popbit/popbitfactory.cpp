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

#include "popbitfactory.h"
#include "impl/popbitfoldedbitscan.hpp"
#include "impl/popbitplainbitscan.hpp"
#include "impl/popbitstd.hpp"

namespace Glaurung {

class PopBitDebug final : public IPopBit
{
    friend class PopBitFactory;

public:
    PopBitDebug() = default;
    virtual ~PopBitDebug() = default;

    Square first_1(const Bitboard &b) const override
    {
        auto results = instances_
                       | std::views::transform([&b](const auto &it) { return it->first_1(b); })
                       | std::ranges::to<std::vector<Square>>();
        if (results[0] != results[1]) {
            assert(false);
            std::abort();
        }
        if (results[1] != results[2]) {
            assert(false);
            std::abort();
        }
        return results[0];
    }

    Square pop_1st_bit(Bitboard &b) const override
    {
        auto results = instances_ | std::views::transform([&b](const auto &it) {
                           Bitboard bTmp{b};
                           return it->pop_1st_bit(bTmp);
                       })
                       | std::ranges::to<std::vector<Square>>();
        if (results[0] != results[1]) {
            assert(false);
            std::abort();
        }
        if (results[1] != results[2]) {
            assert(false);
            std::abort();
        }
        return instances_[0]->pop_1st_bit(b);
    }

private:
    std::vector<std::unique_ptr<IPopBit>> instances_{[]() {
        std::vector<std::unique_ptr<IPopBit>> result;
        result.push_back(PopBitFactory::Create(PopBitFactory::IMPL::STD));
        result.push_back(PopBitFactory::Create(PopBitFactory::IMPL::G22_FOLDED_BITSCAN));
        result.push_back(PopBitFactory::Create(PopBitFactory::IMPL::G22_PLAIN_BITSCAN));
        return result;
    }()};
};

std::unique_ptr<IPopBit> PopBitFactory::Create(const PopBitFactory::IMPL impl)
{
    switch (impl) {
    case IMPL::STD:
        return std::unique_ptr<IPopBit>(new PopBitStd());
    case IMPL::G22_FOLDED_BITSCAN:
        return std::unique_ptr<IPopBit>(new PopBitFoldedBitscan());
    case IMPL::G22_PLAIN_BITSCAN:
        return std::unique_ptr<IPopBit>(new PopBitPlainBitscan());
    case IMPL::DEBUG:
        return std::unique_ptr<IPopBit>(new PopBitDebug());
    }
    return nullptr;
}

} // namespace Glaurung
