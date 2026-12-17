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

#ifndef PAWNINFOTABLETHREADSAFE_HPP
#define PAWNINFOTABLETHREADSAFE_HPP

#include "pawninfotable.hpp"
#include <mutex>
#include <shared_mutex>

namespace Glaurung {

class PawnInfoTableThreadSafe final : public PawnInfoTable
{
    friend class PawnInfoTableFactory;

public:
    virtual ~PawnInfoTableThreadSafe() = default;

    void clear() override
    {
        std::lock_guard<std::shared_mutex> lock(mtx_);
        PawnInfoTable::clear();
    }

private:
    mutable std::shared_mutex mtx_;

    PawnInfoTableThreadSafe() = default;

    IPawnInfo *FindEntry(const pawnStructureKey &key) const override
    {
        std::shared_lock<std::shared_mutex> lock(mtx_);
        return PawnInfoTable::FindEntry(key);
    }

    IPawnInfo &InsertAndReturn(const pawnStructureKey &key, const IPawnInfo::info &info) override
    {
        std::lock_guard<std::shared_mutex> lock(mtx_);
        return PawnInfoTable::InsertAndReturn(key, info);
    }
};

} // namespace Glaurung

#endif // PAWNINFOTABLETHREADSAFE_HPP
