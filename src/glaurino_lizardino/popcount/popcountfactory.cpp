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

#include "popcountfactory.h"
#include "impl/popcountloop.hpp"
#include "impl/popcountstd.hpp"
#include "impl/popcountswar32.hpp"
#include "impl/popcountswar64.hpp"

namespace Glaurung {

class PopCountDebug final : public IPopCount
{
    friend class PopCountFactory;

public:
    PopCountDebug() = default;
    virtual ~PopCountDebug() = default;

    std::uint8_t count_1s(const Bitboard &b) const override
    {
        auto results = instances_
                       | std::views::transform([&b](const auto &it) { return it->count_1s(b); })
                       | std::ranges::to<std::vector<std::uint8_t>>();
        if (results[0] != results[1]) {
            assert(false);
            std::abort();
        }
        if (results[1] != results[2]) {
            assert(false);
            std::abort();
        }
        if (results[2] != results[3]) {
            assert(false);
            std::abort();
        }
        return results[0];
    }

    std::uint8_t count_1s_max_15(const Bitboard &b) const override
    {
        auto results = instances_ | std::views::transform([&b](const auto &it) {
                           return it->count_1s_max_15(b);
                       })
                       | std::ranges::to<std::vector<std::uint8_t>>();
        if (results[0] != results[1]) {
            assert(false);
            std::abort();
        }
        if (results[1] != results[2]) {
            assert(false);
            std::abort();
        }
        if (results[2] != results[3]) {
            assert(false);
            std::abort();
        }
        return results[0];
    }

private:
    std::vector<std::unique_ptr<IPopCount>> instances_{[]() {
        std::vector<std::unique_ptr<IPopCount>> result;
        result.push_back(PopCountFactory::Create(PopCountFactory::IMPL::STD));
        result.push_back(PopCountFactory::Create(PopCountFactory::IMPL::G22_SWAR64));
        result.push_back(PopCountFactory::Create(PopCountFactory::IMPL::G22_SWAR32));
        result.push_back(PopCountFactory::Create(PopCountFactory::IMPL::G22_LOOP));
        return result;
    }()};
};

std::unique_ptr<IPopCount> PopCountFactory::Create(const PopCountFactory::IMPL impl)
{
    switch (impl) {
    case IMPL::STD:
        return std::unique_ptr<IPopCount>(new PopCountStd());
    case IMPL::G22_SWAR64:
        return std::unique_ptr<IPopCount>(new PopCountSwar64());
    case IMPL::G22_SWAR32:
        return std::unique_ptr<IPopCount>(new PopCountSwar32());
    case IMPL::G22_LOOP:
        return std::unique_ptr<IPopCount>(new PopCountLoop());
    case IMPL::DEBUG:
        return std::unique_ptr<IPopCount>(new PopCountDebug());
    }
    return nullptr;
}

} // namespace Glaurung
