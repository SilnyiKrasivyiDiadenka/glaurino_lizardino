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

#include "transpositiontablefactory.h"
#include "impl/transpositiontable.hpp"
#include "impl/transpositiontablemap.hpp"
#include "impl/transpositiontablenull.hpp"
#include "impl/transpositiontableproxythreadsafe.hpp"
#include "impl/transpositiontablesafer.hpp"

namespace Glaurung {

std::unique_ptr<ITranspositionTable> TranspositionTableFactory::Create(const std::size_t mbSize,
                                                                       const bool ensureThreadSafety,
                                                                       const IMPL impl)
{
    std::unique_ptr<ITranspositionTable> inst;

    switch (impl) {
    case IMPL::G22:
        inst = std::unique_ptr<ITranspositionTable>(new TranspositionTable(mbSize));
        break;
    case IMPL::G22_SAFER:
        inst = std::unique_ptr<ITranspositionTable>(new TranspositionTableSafer(mbSize));
        break;
    case IMPL::MAP:
        inst = std::unique_ptr<ITranspositionTable>(new TranspositionTableMap(mbSize));
        break;
    case IMPL::NUL:
        inst = std::unique_ptr<ITranspositionTable>(new TranspositionTableNull());
        break;
    }

    if (ensureThreadSafety && threadUnsafeImpls_.contains(impl)) {
        return std::unique_ptr<ITranspositionTable>(
            new TranspositionTableProxyThreadsafe(std::move(inst)));
    } else {
        return inst;
    }
}

} // namespace Glaurung
