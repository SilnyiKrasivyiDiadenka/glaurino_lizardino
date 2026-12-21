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

#if !defined(SEARCH_H_INCLUDED)
#define SEARCH_H_INCLUDED

////
//// Includes
////

#include "depth.h"
#include "glaurino_lizardino/book/ibook.h"
#include "glaurino_lizardino/move/movefactory.h"
#include "glaurino_lizardino/position/iposition.h"
#include "glaurino_lizardino/searchmovestatistics/searchmovestatisticsfactory.h"
#include "glaurino_lizardino/transpositiontable/itranspositiontable.h"
#include "value.h"
#include <mutex>

namespace Glaurung {

////
//// Constants
////

const int PLY_MAX = 100;
const int PLY_MAX_PLUS_2 = 102;

////
//// Types
////

/// The SearchStack struct keeps track of the information we need to remember
/// from nodes shallower and deeper in the tree during the search.  Each
/// search thread has its own array of SearchStack objects, indexed by the
/// current ply.

struct SearchStackEntry
{
    MoveList pv{};
    std::unique_ptr<IMove> currentMove{MoveFactory::CreateNone()};
    Value currentMoveCaptureValue{VALUE_NONE};
    std::unique_ptr<IMove> mateKiller{MoveFactory::CreateNone()};
    std::unique_ptr<IMove> killer1{MoveFactory::CreateNone()};
    std::unique_ptr<IMove> killer2{MoveFactory::CreateNone()};
    std::unique_ptr<IMove> threatMove{MoveFactory::CreateNone()};
    Depth reduction{Depth(0)};

    SearchStackEntry() = default;

    SearchStackEntry(const SearchStackEntry &other)
        : pv(MoveListClone(other.pv))
        , currentMove(other.currentMove->Clone())
        , currentMoveCaptureValue(other.currentMoveCaptureValue)
        , mateKiller(other.mateKiller->Clone())
        , killer1(other.killer1->Clone())
        , killer2(other.killer2->Clone())
        , threatMove(other.threatMove->Clone())
        , reduction(other.reduction)
    {}

    SearchStackEntry &operator=(const SearchStackEntry &other)
    {
        pv = MoveListClone(other.pv);
        currentMove = other.currentMove->Clone();
        currentMoveCaptureValue = other.currentMoveCaptureValue;
        mateKiller = other.mateKiller->Clone();
        killer1 = other.killer1->Clone();
        killer2 = other.killer2->Clone();
        threatMove = other.threatMove->Clone();
        reduction = other.reduction;
        return *this;
    }
};

typedef std::vector<SearchStackEntry> SearchStack;

////
//// Global variables
////

extern std::unique_ptr<ITranspositionTable> TT;

extern int ActiveThreads;

extern std::mutex SMPLock;

// Perhaps better to make H local, and pass as parameter to MovePicker?
inline std::unique_ptr<ISearchMoveStatistics> H{SearchMoveStatisticsFactory::Create()};

extern std::unique_ptr<IBook> OpeningBook;

////
//// Prototypes
////

extern void init_threads();
extern void stop_threads();
extern void think(const IPosition &pos,
                  bool infinite,
                  bool ponder,
                  int time,
                  int increment,
                  int movesToGo,
                  int maxDepth,
                  int maxNodes,
                  int maxTime,
                  const MoveList &searchMoves);
extern int64_t nodes_searched();

} // namespace Glaurung

#endif // !defined(SEARCH_H_INCLUDED)
