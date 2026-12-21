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

#if !defined(THREAD_H_INCLUDED)
#define THREAD_H_INCLUDED

////
//// Includes
////

#include "glaurino_lizardino/position/iposition.h"
#include "movepick.h"
#include "search.h"
#include <atomic>
#include <mutex>
#include <thread>

namespace Glaurung {

////
//// Constants and variables
////

const int THREAD_MAX = 8;

////
//// Types
////

struct SplitPoint
{
    SplitPoint *parent{nullptr};
    std::unique_ptr<IPosition> pos{nullptr};
    std::array<SearchStack, THREAD_MAX> sstack{};
    SearchStack *parentSstack{nullptr};
    int ply{};
    Depth depth{};
    std::atomic<Value> alpha{};
    std::atomic<Value> beta{};
    std::atomic<Value> bestValue{};
    bool pvNode{};
    Bitboard dcCandidates{};
    int master{};
    std::array<int, THREAD_MAX> slaves{};
    std::mutex mtx{};
    MovePicker *mp{nullptr};
    std::atomic<int> moves{};
    std::atomic<int> cpus{};
    std::atomic<bool> finished{};
};

struct alignas(64) Thread
{
    std::jthread worker;
    SplitPoint *splitPoint{nullptr};
    std::atomic<int> activeSplitPoints{0};
    std::atomic<std::uint64_t> nodes{0};
    std::atomic<bool> failHighPly1{false};
    std::atomic<bool> stop{false};
    std::atomic<bool> running{false};
    std::atomic<bool> idle{false};
    std::atomic<bool> workIsWaiting{false};
    std::atomic<bool> printCurrentLine{false};
};

} // namespace Glaurung

#endif // !defined(THREAD_H_INCLUDED)
