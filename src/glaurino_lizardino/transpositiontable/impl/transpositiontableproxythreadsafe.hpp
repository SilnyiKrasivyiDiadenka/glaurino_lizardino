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

#ifndef TRANSPOSITIONTABLEPROXYTHREADSAFE_HPP
#define TRANSPOSITIONTABLEPROXYTHREADSAFE_HPP

#include "../itranspositiontable.h"
#include <memory>
#include <mutex>
#include <shared_mutex>

namespace Glaurung {

class TranspositionTableProxyThreadsafe final : public ITranspositionTable
{
public:
    virtual ~TranspositionTableProxyThreadsafe() = default;

    void set_size(const std::size_t mbSize) override
    {
        std::lock_guard<std::shared_mutex> lock(mtx_);
        return ttInst_->set_size(mbSize);
    }

    void clear() override
    {
        std::lock_guard<std::shared_mutex> lock(mtx_);
        return ttInst_->clear();
    }

    void store(const IPosition &pos,
               const Value v,
               const Depth d,
               const IMove &m,
               const ValueType type) override
    {
        std::lock_guard<std::shared_mutex> lock(mtx_);
        return ttInst_->store(pos, v, d, m, type);
    }

    void update_value(const IPosition &pos,
                      const Value v,
                      const Depth d,
                      const ValueType type) override
    {
        std::lock_guard<std::shared_mutex> lock(mtx_);
        return ttInst_->update_value(pos, v, d, type);
    }

    retrieveStructure retrieve(const IPosition &pos) const override
    {
        std::shared_lock<std::shared_mutex> lock(mtx_);
        return ttInst_->retrieve(pos);
    }

    void new_search() override
    {
        std::lock_guard<std::shared_mutex> lock(mtx_);
        return ttInst_->new_search();
    }

    void insert_pv(const IPosition &pos, const MoveList &pv) override
    {
        std::lock_guard<std::shared_mutex> lock(mtx_);
        return ttInst_->insert_pv(pos, pv);
    }

    std::size_t full() const override
    {
        std::shared_lock<std::shared_mutex> lock(mtx_);
        return ttInst_->full();
    }

private:
    const std::unique_ptr<ITranspositionTable> ttInst_;
    mutable std::shared_mutex mtx_{};

    TranspositionTableProxyThreadsafe(std::unique_ptr<ITranspositionTable> inst)
        : ttInst_(std::move(inst))
    {}

    friend class TranspositionTableFactory;
};

} // namespace Glaurung

#endif // TRANSPOSITIONTABLEPROXYTHREADSAFE_HPP
