/*
  Glaurung, a UCI chess playing engine.
  Copyright (C) 2004-2008 Tord Romstad

  Glaurung is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.
  
  Glaurung is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.
  
  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef SEARCHMOVESTATISTICS_HPP
#define SEARCHMOVESTATISTICS_HPP

#include "../isearchmovestatistics.h"
#include <algorithm>
#include <array>

namespace Glaurung {

class SearchMoveStatistics : public ISearchMoveStatistics
{
    friend class SearchMoveStatisticsFactory;

public:
    virtual ~SearchMoveStatistics() = default;

    void Clear() override
    {
        std::ranges::for_each(history_ | std::views::join, [](auto &it) { it = 0; });
        std::ranges::for_each(successCount_ | std::views::join, [](auto &it) { it = 0; });
        std::ranges::for_each(failureCount_ | std::views::join, [](auto &it) { it = 0; });
    }

    void Success(const Piece p, const IMove &m, const Depth d) override
    {
        assert(piece_is_ok(p));
        assert(m.IsOk());

        history_[p][m.SquareTo()] += (static_cast<std::uint32_t>(d) * static_cast<std::uint32_t>(d));
        successCount_[p][m.SquareTo()]++;

        // Prevent history overflow:
        if (history_[p][m.SquareTo()] >= historyMax_) {
            std::ranges::for_each(history_ | std::views::join, [](auto &it) { it /= 2; });
        }
    }

    void Failure(const Piece p, const IMove &m) override
    {
        assert(piece_is_ok(p));
        assert(m.IsOk());

        failureCount_[p][m.SquareTo()]++;
    }

    std::uint32_t MoveOrderingScore(const Piece p, const IMove &m) const override
    {
        assert(piece_is_ok(p));
        assert(m.IsOk());

        return history_[p][m.SquareTo()];
    }

    bool OkToPrune(const Piece p, const IMove &m, const Depth d) const override
    {
        assert(piece_is_ok(p));
        assert(m.IsOk());
        assert(d >= 0);

        return (std::abs(static_cast<std::int32_t>(d)) * successCount_[p][m.SquareTo()]
                < failureCount_[p][m.SquareTo()]);
    }

    std::uint32_t GetHistoryMax() const override { return historyMax_; }

protected:
    SearchMoveStatistics() = default;

private:
    /// HistoryMax controls how often the history counters will be scaled down:
    /// When the history score for a move gets bigger than HistoryMax, all
    /// entries in the table are divided by 2.  It is difficult to guess what
    /// the ideal value of this constant is.  Scaling down the scores often has
    /// the effect that parts of the search tree which have been searched
    /// recently have a bigger importance for move ordering than the moves which
    /// have been searched a long time ago.
    ///
    /// Note that HistoryMax should probably be changed whenever the constant
    /// OnePly in depth.h is changed.  This is somewhat annoying.  Perhaps it
    /// would be better to scale down the history table at regular intervals?
    static constexpr std::uint32_t historyMax_{50000};

    std::array<std::array<std::uint32_t, 64>, 16> history_{};
    std::array<std::array<std::uint32_t, 64>, 16> successCount_{};
    std::array<std::array<std::uint32_t, 64>, 16> failureCount_{};
};

} // namespace Glaurung

#endif // SEARCHMOVESTATISTICS_HPP
