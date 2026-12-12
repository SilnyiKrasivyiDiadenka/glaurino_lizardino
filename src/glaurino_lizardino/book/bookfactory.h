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

#ifndef BOOKFACTORY_H
#define BOOKFACTORY_H

#include "ibook.h"
#include <memory>

namespace Glaurung {
enum class IMPL { STD };

class BookFactory
{
public:
    enum class IMPL { G22_POLYGLOT, POLYGLOT_IN_MEMORY };

    static std::unique_ptr<IBook> Create(const IMPL impl = IMPL::POLYGLOT_IN_MEMORY);
};

} // namespace Glaurung

#endif // BOOKFACTORY_H
