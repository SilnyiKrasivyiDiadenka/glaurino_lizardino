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

#ifndef IPOSITIONHISTORY_H
#define IPOSITIONHISTORY_H

#include "../../glaurino_lizardino/position/iposition.h"
#include <memory>

namespace Glaurung {

class IPositionHistory
{
public:
    virtual ~IPositionHistory() = default;

    virtual std::unique_ptr<IPositionHistory> Clone() = 0;

    virtual void AddPosition(const IPosition &pos) = 0;
    virtual bool IsDrawByRepetition3() const = 0;

    virtual std::size_t Size() const = 0;
    virtual void Clear() = 0;
};

struct positionHistoryHolder
{
    std::unique_ptr<IPositionHistory> positionHistory{nullptr};

    positionHistoryHolder(const std::unique_ptr<IPositionHistory> &history)
        : positionHistory(history->Clone())
    {}

    positionHistoryHolder(const positionHistoryHolder &other)
        : positionHistory(other.positionHistory->Clone())
    {}
};

} // namespace Glaurung

#endif // IPOSITIONHISTORY_H
