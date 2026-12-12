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

#include "bookfactory.h"
#include "impl/bookpolyglot.hpp"
#include "impl/bookpolyglotinmemory.hpp"

namespace Glaurung {

std::unique_ptr<Glaurung::IBook> BookFactory::Create(const BookFactory::IMPL impl)
{
    switch (impl) {
    case IMPL::G22_POLYGLOT:
        return std::unique_ptr<IBook>(new BookPolyGlot());
    case IMPL::POLYGLOT_IN_MEMORY:
        return std::unique_ptr<IBook>(new BookPolyGlotInMemory());
    }
    return nullptr;
}

} // namespace Glaurung
