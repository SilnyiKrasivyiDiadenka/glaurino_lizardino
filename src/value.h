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

#if !defined(VALUE_H_INCLUDED)
#define VALUE_H_INCLUDED

////
//// Includes
////

#include "piece.h"
#include <cstdint>

namespace Glaurung {

////
//// Types
////

enum class ValueType {
    VALUE_TYPE_NONE,
    VALUE_TYPE_UPPER, // Upper bound
    VALUE_TYPE_LOWER, // Lower bound
    VALUE_TYPE_EXACT  // Exact score
};

typedef std::int16_t Value;
inline constexpr Value VALUE_DRAW = 0;
inline constexpr Value VALUE_KNOWN_WIN = 15000;
inline constexpr Value VALUE_MATE = 30000;
inline constexpr Value VALUE_INFINITE = 30001;
inline constexpr Value VALUE_NONE = 30002;

////
//// Constants and variables
////

/// Piece values, middle game and endgame

/// Important: If the material values are changed, one must also
/// adjust the piece square tables, and the method game_phase() in the
/// Position class!

inline constexpr Value PawnValueMidgame = Value(0xCC);
inline constexpr Value PawnValueEndgame = Value(0x100);
inline constexpr Value KnightValueMidgame = Value(0x340);
inline constexpr Value KnightValueEndgame = Value(0x340);
inline constexpr Value BishopValueMidgame = Value(0x340);
inline constexpr Value BishopValueEndgame = Value(0x340);
inline constexpr Value RookValueMidgame = Value(0x505);
inline constexpr Value RookValueEndgame = Value(0x505);
inline constexpr Value QueenValueMidgame = Value(0xA00);
inline constexpr Value QueenValueEndgame = Value(0xA00);

inline constexpr std::array<Value, 17> PieceValueMidgame = {Value(0),
                                                            PawnValueMidgame,
                                                            KnightValueMidgame,
                                                            BishopValueMidgame,
                                                            RookValueMidgame,
                                                            QueenValueMidgame,
                                                            Value(0),
                                                            Value(0),
                                                            Value(0),
                                                            PawnValueMidgame,
                                                            KnightValueMidgame,
                                                            BishopValueMidgame,
                                                            RookValueMidgame,
                                                            QueenValueMidgame,
                                                            Value(0),
                                                            Value(0),
                                                            Value(0)};

inline constexpr std::array<Value, 17> PieceValueEndgame = {Value(0),
                                                            PawnValueEndgame,
                                                            KnightValueEndgame,
                                                            BishopValueEndgame,
                                                            RookValueEndgame,
                                                            QueenValueEndgame,
                                                            Value(0),
                                                            Value(0),
                                                            Value(0),
                                                            PawnValueEndgame,
                                                            KnightValueEndgame,
                                                            BishopValueEndgame,
                                                            RookValueEndgame,
                                                            QueenValueEndgame,
                                                            Value(0),
                                                            Value(0),
                                                            Value(0)};

/// Bonus for having the side to move

inline constexpr Value TempoValueMidgame{50};
inline constexpr Value TempoValueEndgame{20};

////
//// Inline functions
////

inline Value value_mate_in(int ply)
{
    return Value(VALUE_MATE - Value(ply));
}

inline Value value_mated_in(int ply)
{
    return Value(-VALUE_MATE + Value(ply));
}

inline bool is_upper_bound(ValueType vt)
{
    return ((vt == ValueType::VALUE_TYPE_UPPER) || (vt == ValueType::VALUE_TYPE_EXACT));
}

inline bool is_lower_bound(ValueType vt)
{
    return ((vt == ValueType::VALUE_TYPE_LOWER) || (vt == ValueType::VALUE_TYPE_EXACT));
}

inline Value piece_value_midgame(PieceType pt)
{
    return PieceValueMidgame[pt];
}

inline Value piece_value_endgame(PieceType pt)
{
    return PieceValueEndgame[pt];
}

inline Value piece_value_midgame(Piece p)
{
    return PieceValueMidgame[p];
}

inline Value piece_value_endgame(Piece p)
{
    return PieceValueEndgame[p];
}

////
//// Prototypes
////

extern Value value_to_tt(Value v, int ply);
extern Value value_from_tt(Value v, int ply);
extern int value_to_centipawns(Value v);
extern Value value_from_centipawns(int cp);
extern const std::string value_to_string(Value v);

} // namespace Glaurung

#endif // !defined(VALUE_H_INCLUDED)
