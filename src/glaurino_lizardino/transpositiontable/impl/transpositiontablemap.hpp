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

#ifndef TRANSPOSITIONTABLEMAP_HPP
#define TRANSPOSITIONTABLEMAP_HPP

#include "../../positionhash/positionhashfactory.h"
#include "../itranspositiontable.h"
#include <unordered_map>

namespace Glaurung {

class TranspositionTableMap final : public ITranspositionTable
{
    friend class TranspositionTableFactory;

public:
    virtual ~TranspositionTableMap() = default;

    void set_size(const std::size_t mbSize) override
    {
        mapMaxSize_ = EstimateMapSizeForTargetMb(mbSize);
        if (map_.size() <= mapMaxSize_) {
            map_.reserve(mapMaxSize_);
            return;
        }
        std::unordered_map<IPositionHash::Hash, retrieveStructure> smaller;
        smaller.reserve(mapMaxSize_);
        std::size_t kept{0};
        for (auto &[k, v] : map_) {
            if (kept >= mapMaxSize_) {
                break;
            }
            smaller.emplace(std::move(k), std::move(v));
            ++kept;
        }
        map_.swap(smaller);
    }

    void clear() override { map_.clear(); }

    void store(const IPosition &pos,
               const Value v,
               const Depth d,
               const IMove &m,
               const ValueType type) override
    {
        assert(!m.IsNull());
        assert(!m.IsNone());

        const auto positionHash{ComputePositionHash(pos)};

        retrieveStructure str{};
        str.found = true;
        str.value = v;
        str.depth = d;
        str.move = m.Clone();
        str.valueType = type;

        map_.insert_or_assign(positionHash, str);

        while (map_.size() > mapMaxSize_) {
            map_.erase(map_.begin());
        }
    }

    void update_value(const IPosition &pos,
                      const Value v,
                      const Depth d,
                      const ValueType type) override
    {
        const auto positionHash{ComputePositionHash(pos)};
        if (map_.contains(positionHash)) {
            map_[positionHash].value = v;
            map_[positionHash].depth = d;
            map_[positionHash].valueType = type;
            return;
        }
    }

    retrieveStructure retrieve(const IPosition &pos) const override
    {
        const auto positionHash{ComputePositionHash(pos)};
        if (map_.contains(positionHash)) {
            return map_.at(positionHash);
        } else {
            retrieveStructure result{};
            result.found = false;
            return result;
        }
    }

    void new_search() override {}

    void insert_pv(const IPosition &pos, const MoveList &pv) override
    {
        auto p = pos.clone();
        for (const auto &nextMove : pv) {
            assert(!nextMove->IsNone());
            assert(!nextMove->IsNull());
            store(*p, VALUE_NONE, Depth(0), *nextMove, ValueType::VALUE_TYPE_NONE);
            p->do_move(*nextMove);
        }
    }

    std::size_t full() const override
    {
        return static_cast<std::size_t>(1000.0 * map_.size() / mapMaxSize_);
    }

private:
    std::unordered_map<IPositionHash::Hash, retrieveStructure> map_{};
    std::size_t mapMaxSize_{0};

    std::unique_ptr<IPositionHash> posHasher_{
        PositionHashFactory::Create(PositionHashFactory::IMPL::G22_ZOBRIST)};

    TranspositionTableMap() = delete;

    TranspositionTableMap(std::size_t mbSize) { set_size(mbSize); }

    std::size_t EstimateMapSizeForTargetMb(std::size_t mbSize) const
    {
        constexpr std::size_t overhead{32 + 16};
        const auto sampleMove{MoveFactory::CreateNone()};
        return (mbSize * 1024 * 1024)
               / (sizeof(IPositionHash::Hash) + sizeof(retrieveStructure) + sampleMove->SizeOf()
                  + overhead);
    }

    IPositionHash::Hash ComputePositionHash(const IPosition &pos) const
    {
        return posHasher_->ComputeHash(pos);
    }
};

} // namespace Glaurung

#endif // TRANSPOSITIONTABLEMAP_HPP
