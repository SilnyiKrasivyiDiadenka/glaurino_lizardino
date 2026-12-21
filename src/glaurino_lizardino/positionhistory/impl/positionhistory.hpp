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

#ifndef POSITIONHISTORY_HPP
#define POSITIONHISTORY_HPP

#include "../../positionhash/positionhashfactory.h"
#include "../ipositionhistory.h"
#include <algorithm>
#include <unordered_map>
#include <vector>

namespace Glaurung {

class PositionHistory final : public IPositionHistory
{
    friend class PositionHistoryFactory;

public:
    virtual ~PositionHistory() = default;

    std::unique_ptr<IPositionHistory> Clone() override
    {
        return std::unique_ptr<IPositionHistory>(new PositionHistory(*this));
    }

    void AddPosition(const IPosition &pos) override
    {
        const auto hash{posHasher_->ComputeHash(pos)};
        history_.push_back(hash);
        repetitonCounter_[hash]++;
    }

    bool IsDrawByRepetition3() const override
    {
        return std::ranges::any_of(repetitonCounter_, [](const auto &it) { return it.second >= 3; });
    }

    std::size_t Size() const override { return history_.size(); }

    void Clear() override
    {
        history_.clear();
        repetitonCounter_.clear();
    }

private:
    std::vector<IPositionHash::Hash> history_{};
    std::unordered_map<IPositionHash::Hash, std::uint8_t> repetitonCounter_{};

    std::unique_ptr<IPositionHash> posHasher_{
        PositionHashFactory::Create(PositionHashFactory::IMPL::G22_ZOBRIST)};

    PositionHistory() = default;

    PositionHistory(const PositionHistory &other)
        : history_(other.history_)
        , repetitonCounter_(other.repetitonCounter_)
        , posHasher_(other.posHasher_->Clone())
    {}
};

} // namespace Glaurung

#endif // POSITIONHISTORY_HPP
