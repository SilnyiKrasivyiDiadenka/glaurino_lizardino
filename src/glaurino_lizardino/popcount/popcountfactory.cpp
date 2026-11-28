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

std::unique_ptr<Glaurung::IPopCount> Glaurung::PopCountFactory::Create(
    const PopCountFactory::IMPL impl)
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
    }
    return nullptr;
}

} // namespace Glaurung
