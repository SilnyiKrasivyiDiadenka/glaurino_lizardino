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

#ifndef SEARCHMOVESTATISTICSTHREADSAFE_HPP
#define SEARCHMOVESTATISTICSTHREADSAFE_HPP

#include "searchmovestatistics.hpp"
#include <mutex>
#include <shared_mutex>

namespace Glaurung {

class SearchMoveStatisticsThreadSafe final : public SearchMoveStatistics
{
    friend class SearchMoveStatisticsFactory;

public:
    virtual ~SearchMoveStatisticsThreadSafe() = default;

    void Clear() override
    {
        std::lock_guard<std::shared_mutex> lockHistory(mtxHistory_);
        std::lock_guard<std::shared_mutex> lockSuccessCount(mtxSuccessCount_);
        std::lock_guard<std::shared_mutex> lockFailureCount(mtxFailureCount_);
        return SearchMoveStatistics::Clear();
    }

    void Success(const Piece p, const IMove &m, const Depth d) override
    {
        std::lock_guard<std::shared_mutex> lockHistory(mtxHistory_);
        std::lock_guard<std::shared_mutex> lockSuccessCount(mtxSuccessCount_);
        return SearchMoveStatistics::Success(p, m, d);
    }

    void Failure(const Piece p, const IMove &m) override
    {
        std::lock_guard<std::shared_mutex> lockFailureCount(mtxFailureCount_);
        return SearchMoveStatistics::Failure(p, m);
    }

    std::uint32_t MoveOrderingScore(const Piece p, const IMove &m) const override
    {
        std::shared_lock<std::shared_mutex> lockHistory(mtxHistory_);
        return SearchMoveStatistics::MoveOrderingScore(p, m);
    }

    bool OkToPrune(const Piece p, const IMove &m, const Depth d) const override
    {
        std::shared_lock<std::shared_mutex> lockSuccessCount(mtxSuccessCount_);
        std::shared_lock<std::shared_mutex> lockFailureCount(mtxFailureCount_);
        return SearchMoveStatistics::OkToPrune(p, m, d);
    }

private:
    mutable std::shared_mutex mtxHistory_;
    mutable std::shared_mutex mtxSuccessCount_;
    mutable std::shared_mutex mtxFailureCount_;

    SearchMoveStatisticsThreadSafe() = default;
};

} // namespace Glaurung

#endif // SEARCHMOVESTATISTICSTHREADSAFE_HPP
