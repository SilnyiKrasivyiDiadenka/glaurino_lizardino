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

////
//// Includes
////

#include "piece.h"
#include <cstring>

namespace Glaurung {

////
//// Constants and variables
////

const std::array<int, 18> SlidingArray = {0, 0, 0, 1, 2, 3, 0, 0, 0, 0, 0, 1, 2, 3, 0, 0, 0, 0};

const std::array<std::array<squareDeltaType, 16>, 16> Directions = {{
    {SquareDelta::ZERO},
    {SquareDelta::NW, SquareDelta::NE, SquareDelta::ZERO},
    {SquareDelta::SSW,
     SquareDelta::SSE,
     SquareDelta::SWW,
     SquareDelta::SEE,
     SquareDelta::NWW,
     SquareDelta::NEE,
     SquareDelta::NNW,
     SquareDelta::NNE,
     SquareDelta::ZERO},
    {SquareDelta::SE, SquareDelta::SW, SquareDelta::NE, SquareDelta::NW, SquareDelta::ZERO},
    {SquareDelta::S, SquareDelta::E, SquareDelta::W, SquareDelta::N, SquareDelta::ZERO},
    {SquareDelta::S,
     SquareDelta::E,
     SquareDelta::W,
     SquareDelta::N,
     SquareDelta::SE,
     SquareDelta::SW,
     SquareDelta::NE,
     SquareDelta::NW,
     SquareDelta::ZERO},
    {SquareDelta::S,
     SquareDelta::E,
     SquareDelta::W,
     SquareDelta::N,
     SquareDelta::SE,
     SquareDelta::SW,
     SquareDelta::NE,
     SquareDelta::NW,
     SquareDelta::ZERO},
    {SquareDelta::ZERO},
    {SquareDelta::ZERO},
    {SquareDelta::SW, SquareDelta::SE, SquareDelta::ZERO},
    {SquareDelta::SSW,
     SquareDelta::SSE,
     SquareDelta::SWW,
     SquareDelta::SEE,
     SquareDelta::NWW,
     SquareDelta::NEE,
     SquareDelta::NNW,
     SquareDelta::NNE,
     SquareDelta::ZERO},
    {SquareDelta::SE, SquareDelta::SW, SquareDelta::NE, SquareDelta::NW, SquareDelta::ZERO},
    {SquareDelta::S, SquareDelta::E, SquareDelta::W, SquareDelta::N, SquareDelta::ZERO},
    {SquareDelta::S,
     SquareDelta::E,
     SquareDelta::W,
     SquareDelta::N,
     SquareDelta::SE,
     SquareDelta::SW,
     SquareDelta::NE,
     SquareDelta::NW,
     SquareDelta::ZERO},
    {SquareDelta::S,
     SquareDelta::E,
     SquareDelta::W,
     SquareDelta::N,
     SquareDelta::SE,
     SquareDelta::SW,
     SquareDelta::NE,
     SquareDelta::NW,
     SquareDelta::ZERO},
}};

const std::array<squareDeltaType, 2> PawnPush = {SquareDelta::N, SquareDelta::S};

////
//// Functions
////

/// Translating piece types to/from English piece letters:

static const char PieceChars[] = " pnbrqk";

char piece_type_to_char(const PieceType pt, const bool upcase = false)
{
    return upcase ? toupper(PieceChars[pt]) : PieceChars[pt];
}

PieceType piece_type_from_char(const char c)
{
    const char *ch = strchr(PieceChars, tolower(c));
    return ch ? PieceType(ch - PieceChars) : NO_PIECE_TYPE;
}

/// piece_is_ok() and piece_type_is_ok(), for debugging:

bool piece_is_ok(const Piece pc)
{
    return piece_type_is_ok(type_of_piece(pc)) && color_is_ok(color_of_piece(pc));
}

bool piece_type_is_ok(const PieceType pc)
{
    return pc >= PAWN && pc <= KING;
}

} // namespace Glaurung
