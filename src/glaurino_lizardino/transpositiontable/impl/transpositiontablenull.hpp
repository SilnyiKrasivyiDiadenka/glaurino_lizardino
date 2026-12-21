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

#ifndef TRANSPOSITIONTABLENULL_HPP
#define TRANSPOSITIONTABLENULL_HPP

#include "../itranspositiontable.h"

namespace Glaurung {

class TranspositionTableNull final : public ITranspositionTable
{
    friend class TranspositionTableFactory;

public:
    virtual ~TranspositionTableNull() = default;

    void set_size(const std::size_t mbSize) override {}

    void clear() override {}

    void store(const IPosition &pos,
               const Value v,
               const Depth d,
               const IMove &m,
               const ValueType type) override
    {}

    void update_value(const IPosition &pos,
                      const Value v,
                      const Depth d,
                      const ValueType type) override
    {}

    retrieveStructure retrieve(const IPosition &pos) const override { return {}; }

    void new_search() override {}

    void insert_pv(const IPosition &pos, const MoveList &pv) override {}

    std::size_t full() const override { return 1000; }

private:
    TranspositionTableNull() = default;
};

} // namespace Glaurung

#endif // TRANSPOSITIONTABLEMAP_HPP
