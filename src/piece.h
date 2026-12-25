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

#if !defined(PIECE_H_INCLUDED)
#define PIECE_H_INCLUDED

////
//// Includes
////

#include "color.h"
#include "square.h"
#include <cstdint>

namespace Glaurung {

////
//// Types
////

typedef std::uint8_t PieceBaseType;

enum PieceType : PieceBaseType {
    NO_PIECE_TYPE = 0,
    PAWN = 1,
    KNIGHT = 2,
    BISHOP = 3,
    ROOK = 4,
    QUEEN = 5,
    KING = 6
};

enum Piece : PieceBaseType {
    NO_PIECE = PieceType::NO_PIECE_TYPE,
    WP = PieceType::PAWN,
    WN = PieceType::KNIGHT,
    WB = PieceType::BISHOP,
    WR = PieceType::ROOK,
    WQ = PieceType::QUEEN,
    WK = PieceType::KING,
    BP = Piece::WP | 0b1000,
    BN = Piece::WN | 0b1000,
    BB = Piece::WB | 0b1000,
    BR = Piece::WR | 0b1000,
    BQ = Piece::WQ | 0b1000,
    BK = Piece::WK | 0b1000,
    EMPTY = 0b0001'0000,
    OUTSIDE = Piece::EMPTY + 1
};

////
//// Constants and variables
////

inline constexpr PieceType PieceTypeMin = PAWN;
inline constexpr PieceType PieceTypeMax = KING;

extern const std::array<int, 18> SlidingArray;
extern const std::array<std::array<squareDeltaType, 16>, 16> Directions;
extern const std::array<squareDeltaType, 2> PawnPush;

////
//// Inline functions
////

inline constexpr auto GetAllWhitePiecesRange()
{
    return std::views::iota(std::to_underlying(WP), std::to_underlying(WK) + 1u)
           | std::views::transform([](const auto &it) -> Piece { return static_cast<Piece>(it); });
}

inline auto GetAllBlackPiecesRange()
{
    return std::views::iota(std::to_underlying(BP), std::to_underlying(BK) + 1u)
           | std::views::transform([](const auto &it) -> Piece { return static_cast<Piece>(it); });
}

inline constexpr auto GetAllPieceTypesRange()
{
    return std::views::iota(std::to_underlying(PAWN), std::to_underlying(KING) + 1u)
           | std::views::transform(
               [](const auto &it) -> PieceType { return static_cast<PieceType>(it); });
}

inline auto GetAllPieceTypesWithoutKingRange()
{
    return std::views::iota(std::to_underlying(PAWN), std::to_underlying(QUEEN) + 1u)
           | std::views::transform(
               [](const auto &it) -> PieceType { return static_cast<PieceType>(it); });
}

inline auto GetAllPieceTypesWithoutPawnWithoutKingRange()
{
    return std::views::iota(std::to_underlying(KNIGHT), std::to_underlying(QUEEN) + 1u)
           | std::views::transform(
               [](const auto &it) -> PieceType { return static_cast<PieceType>(it); });
}

inline PieceType type_of_piece(Piece p)
{
    return static_cast<PieceType>(p & 0b0111);
}

inline Color color_of_piece(Piece p)
{
    assert(p >= WP);
    assert(p <= BK);
    assert(type_of_piece(p) >= PAWN);
    assert(type_of_piece(p) <= KING);
    assert((p >> 3) <= 1);
    return static_cast<Color>((p & 0b1000) >> 3);
}

inline constexpr Piece piece_of_color_and_type(Color c, PieceType pt)
{
    return static_cast<Piece>((static_cast<PieceBaseType>(std::to_underlying(c) & 1) << 3) | pt);
}

inline Piece pawn_of_color(Color c)
{
    return piece_of_color_and_type(c, PAWN);
}

inline Piece knight_of_color(Color c)
{
    return piece_of_color_and_type(c, KNIGHT);
}

inline Piece bishop_of_color(Color c)
{
    return piece_of_color_and_type(c, BISHOP);
}

inline Piece rook_of_color(Color c)
{
    return piece_of_color_and_type(c, ROOK);
}

inline Piece queen_of_color(Color c)
{
    return piece_of_color_and_type(c, QUEEN);
}

inline Piece king_of_color(Color c)
{
    return piece_of_color_and_type(c, KING);
}

inline int piece_is_slider(Piece p)
{
    return SlidingArray[p];
}

inline int piece_type_is_slider(PieceType pt)
{
    return SlidingArray[pt];
}

inline squareDeltaType pawn_push(Color c)
{
    return PawnPush[std::to_underlying(c)];
}

inline Piece piece_of_opposite_color(const Piece p)
{
    switch (p) {
    case WP:
        return BP;
    case WN:
        return BN;
    case WB:
        return BB;
    case WR:
        return BR;
    case WQ:
        return BQ;
    case WK:
        return BK;
    case BP:
        return WP;
    case BN:
        return WN;
    case BB:
        return WB;
    case BR:
        return WR;
    case BQ:
        return WQ;
    case BK:
        return WK;
    case NO_PIECE:
    case EMPTY:
    case OUTSIDE:
    default:
        return p;
    }
}

////
//// Prototypes
////

extern char piece_type_to_char(const PieceType pt, const bool upcase);
extern PieceType piece_type_from_char(const char c);
extern bool piece_is_ok(const Piece pc);
extern bool piece_type_is_ok(const PieceType pt);

} // namespace Glaurung

#endif // !defined(PIECE_H_INCLUDED)
