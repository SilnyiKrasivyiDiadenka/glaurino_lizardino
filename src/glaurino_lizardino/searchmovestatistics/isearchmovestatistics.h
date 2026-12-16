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

#ifndef ISEARCHMOVESTATISTICS_H
#define ISEARCHMOVESTATISTICS_H

#include "../../depth.h"
#include "../../piece.h"
#include "../move/imove.h"
#include <cstdint>

namespace Glaurung {

/// The SearchMoveStatistics class stores statistics about how often different moves have
/// been successful or unsuccessful during the current search.  These
/// statistics are used for reduction and move ordering decisions.

class ISearchMoveStatistics
{
public:
    virtual ~ISearchMoveStatistics() = default;

    /// clears the history tables.
    virtual void Clear() = 0;

    /// registers a move as being successful.  This is done
    /// whenever a non-capturing move causes a beta cutoff in the main search.
    /// The three parameters are the moving piece, the move itself, and the
    /// search depth.
    virtual void Success(const Piece p, const IMove &m, const Depth d) = 0;

    /// registers a move as being unsuccessful.  The function is
    /// called for each non-capturing move which failed to produce a beta cutoff
    /// at a node where a beta cutoff was finally found.
    virtual void Failure(const Piece p, const IMove &m) = 0;

    /// returns an integer value used to order the
    /// non-capturing moves in the MovePicker class.
    virtual std::uint32_t MoveOrderingScore(const Piece p, const IMove &m) const = 0;

    /// decides whether a move has been sufficiently
    /// unsuccessful that it makes sense to prune it entirely.
    virtual bool OkToPrune(const Piece p, const IMove &m, const Depth d) const = 0;

    virtual std::uint32_t GetHistoryMax() const = 0;
};

} // namespace Glaurung

#endif // ISEARCHMOVESTATISTICS_H
