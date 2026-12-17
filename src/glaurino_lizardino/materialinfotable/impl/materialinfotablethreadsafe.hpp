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

#ifndef MATERIALINFOTABLETHREADSAFE_HPP
#define MATERIALINFOTABLETHREADSAFE_HPP

#include "materialinfotable.hpp"
#include <mutex>
#include <shared_mutex>

namespace Glaurung {

class MaterialInfoTableThreadSafe final : public MaterialInfoTable
{
    friend class MaterialInfoTableFactory;

public:
    virtual ~MaterialInfoTableThreadSafe() = default;

    void clear() override
    {
        std::lock_guard<std::shared_mutex> lock(mtx_);
        MaterialInfoTable::clear();
    }

private:
    mutable std::shared_mutex mtx_;

    MaterialInfoTableThreadSafe() = default;

    IMaterialInfo *FindEntry(const Position::materialKey &key) const override
    {
        std::shared_lock<std::shared_mutex> lock(mtx_);
        return MaterialInfoTable::FindEntry(key);
    }

    IMaterialInfo &InsertAndReturn(const Position::materialKey &key,
                                   const IMaterialInfo::info &info) override
    {
        std::lock_guard<std::shared_mutex> lock(mtx_);
        return MaterialInfoTable::InsertAndReturn(key, info);
    }
};

} // namespace Glaurung

#endif // MATERIALINFOTABLETHREADSAFE_HPP
