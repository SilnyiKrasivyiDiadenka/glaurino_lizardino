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

#include <cassert>
#include <ranges>
#if !defined(SQUARE_H_INCLUDED)
#define SQUARE_H_INCLUDED

////
//// Includes
////

#include "color.h"
#include <cstdint>
#include <string>

namespace Glaurung {

////
//// Types
////
typedef std::uint8_t squareBaseType;
typedef std::int8_t squareDeltaType;

enum Square : squareBaseType {
    SQ_A1,
    SQ_B1,
    SQ_C1,
    SQ_D1,
    SQ_E1,
    SQ_F1,
    SQ_G1,
    SQ_H1,
    SQ_A2,
    SQ_B2,
    SQ_C2,
    SQ_D2,
    SQ_E2,
    SQ_F2,
    SQ_G2,
    SQ_H2,
    SQ_A3,
    SQ_B3,
    SQ_C3,
    SQ_D3,
    SQ_E3,
    SQ_F3,
    SQ_G3,
    SQ_H3,
    SQ_A4,
    SQ_B4,
    SQ_C4,
    SQ_D4,
    SQ_E4,
    SQ_F4,
    SQ_G4,
    SQ_H4,
    SQ_A5,
    SQ_B5,
    SQ_C5,
    SQ_D5,
    SQ_E5,
    SQ_F5,
    SQ_G5,
    SQ_H5,
    SQ_A6,
    SQ_B6,
    SQ_C6,
    SQ_D6,
    SQ_E6,
    SQ_F6,
    SQ_G6,
    SQ_H6,
    SQ_A7,
    SQ_B7,
    SQ_C7,
    SQ_D7,
    SQ_E7,
    SQ_F7,
    SQ_G7,
    SQ_H7,
    SQ_A8,
    SQ_B8,
    SQ_C8,
    SQ_D8,
    SQ_E8,
    SQ_F8,
    SQ_G8,
    SQ_H8,
    SQ_NONE
};

enum File : squareBaseType {
    FILE_A,
    FILE_B,
    FILE_C,
    FILE_D,
    FILE_E,
    FILE_F,
    FILE_G,
    FILE_H,
    FILE_NONE
};

enum Rank : squareBaseType {
    RANK_1,
    RANK_2,
    RANK_3,
    RANK_4,
    RANK_5,
    RANK_6,
    RANK_7,
    RANK_8,
    RANK_NONE
};

consteval squareDeltaType SquareDeltaInitCalc(squareDeltaType df, squareDeltaType dr)
{
    return df + 8 * dr;
}

struct SquareDelta
{
    static constexpr squareDeltaType SSW = SquareDeltaInitCalc(-1, -2);
    static constexpr squareDeltaType SS = SquareDeltaInitCalc(0, -2);
    static constexpr squareDeltaType SSE = SquareDeltaInitCalc(1, -2);
    static constexpr squareDeltaType SWW = SquareDeltaInitCalc(-2, -1);
    static constexpr squareDeltaType SW = SquareDeltaInitCalc(-1, -1);
    static constexpr squareDeltaType S = SquareDeltaInitCalc(0, -1);
    static constexpr squareDeltaType SE = SquareDeltaInitCalc(1, -1);
    static constexpr squareDeltaType SEE = SquareDeltaInitCalc(2, -1);
    static constexpr squareDeltaType W = SquareDeltaInitCalc(-1, 0);
    static constexpr squareDeltaType ZERO = SquareDeltaInitCalc(0, 0);
    static constexpr squareDeltaType E = SquareDeltaInitCalc(1, 0);
    static constexpr squareDeltaType NWW = SquareDeltaInitCalc(-2, 1);
    static constexpr squareDeltaType NW = SquareDeltaInitCalc(-1, 1);
    static constexpr squareDeltaType N = SquareDeltaInitCalc(0, 1);
    static constexpr squareDeltaType NE = SquareDeltaInitCalc(1, 1);
    static constexpr squareDeltaType NEE = SquareDeltaInitCalc(2, 1);
    static constexpr squareDeltaType NNW = SquareDeltaInitCalc(-1, 2);
    static constexpr squareDeltaType NN = SquareDeltaInitCalc(0, 2);
    static constexpr squareDeltaType NNE = SquareDeltaInitCalc(1, 2);
};

////
//// Constants
////

inline constexpr squareBaseType FlipMask = 0b0011'1000;
inline constexpr squareBaseType FlopMask = 0b0000'0111;

////
//// Inline functions
////

inline constexpr File operator+(const File x, const int i)
{
    const auto result{static_cast<int>(x) + i};
    assert((result >= FILE_A) && (result <= FILE_H));
    return static_cast<File>(result);
}
inline File operator-(const File x, const int i)
{
    const auto result{static_cast<int>(x) - i};
    assert((result >= FILE_A) && (result <= FILE_H));
    return static_cast<File>(result);
}

inline constexpr Rank operator+(const Rank x, const int i)
{
    const auto result{static_cast<int>(x) + i};
    assert((result >= RANK_1) && (result <= RANK_8));
    return static_cast<Rank>(result);
}
inline Rank operator-(const Rank x, const int i)
{
    const auto result{static_cast<int>(x) - i};
    assert((result >= RANK_1) && (result <= RANK_8));
    return static_cast<Rank>(result);
}

inline constexpr Square operator+(const Square x, const int i)
{
    const auto result{static_cast<int>(x) + i};
    assert((result >= SQ_A1) && (result <= SQ_H8));
    return static_cast<Square>(result);
}
inline constexpr void operator+=(Square &x, const int i)
{
    x = x + i;
}
inline Square operator-(const Square x, const int i)
{
    const auto result{static_cast<int>(x) - i};
    assert((result >= SQ_A1) && (result <= SQ_H8));
    return static_cast<Square>(result);
}
inline void operator--(Square &x, const int)
{
    x = x - 1;
}
inline void operator-=(Square &x, const int i)
{
    x = x - i;
}

inline squareDeltaType CalcSquareDelta(const Square x, const Square y)
{
    return static_cast<squareDeltaType>(static_cast<int>(x) - static_cast<int>(y));
}

inline constexpr Square make_square(const File f, const Rank r)
{
    return static_cast<Square>(f | (r << 3));
}

inline constexpr File square_file(const Square s)
{
    return static_cast<File>(s & 0b111);
}

inline constexpr Rank square_rank(const Square s)
{
    return static_cast<Rank>(s >> 3);
}

inline Square flip_square(const Square s)
{
    return static_cast<Square>(s ^ FlipMask);
}

inline Square flop_square(const Square s)
{
    return static_cast<Square>(s ^ FlopMask);
}

inline Square relative_square(const Color c, const Square s)
{
    return static_cast<Square>(s ^ ((c == Color::WHITE) ? 0 : FlipMask));
}

inline Rank pawn_rank(const Color c, const Square s)
{
    return square_rank(relative_square(c, s));
}

inline Color square_color(const Square s)
{
    return static_cast<Color>((static_cast<int>(square_file(s)) + static_cast<int>(square_rank(s)))
                              & 1);
}

inline squareDeltaType file_distance(const File f1, const File f2)
{
    return (f1 >= f2) ? (f1 - f2) : (f2 - f1);
}

inline squareDeltaType file_distance(const Square s1, const Square s2)
{
    return file_distance(square_file(s1), square_file(s2));
}

inline squareDeltaType rank_distance(const Rank r1, const Rank r2)
{
    return (r1 >= r2) ? (r1 - r2) : (r2 - r1);
}

inline squareDeltaType rank_distance(const Square s1, const Square s2)
{
    return rank_distance(square_rank(s1), square_rank(s2));
}

inline squareDeltaType square_distance(const Square s1, const Square s2)
{
    return std::max(file_distance(s1, s2), rank_distance(s1, s2));
}

inline constexpr bool IsSquareWithDeltaValid(const Square x, const squareDeltaType delta)
{
    const auto sumResult{static_cast<int>(x) + static_cast<int>(delta)};
    return ((sumResult >= SQ_A1) && (sumResult <= SQ_H8));
}

inline constexpr bool IsFileWithDeltaValid(const File x, const int delta)
{
    const auto sumResult{static_cast<int>(x) + static_cast<int>(delta)};
    return ((sumResult >= FILE_A) && (sumResult <= FILE_H));
}

inline constexpr bool IsRankWithDeltaValid(const Rank x, const int delta)
{
    const auto sumResult{static_cast<int>(x) + static_cast<int>(delta)};
    return ((sumResult >= RANK_1) && (sumResult <= RANK_8));
}

inline constexpr auto GetAllSquaresRange()
{
    return std::views::iota(std::to_underlying(SQ_A1), std::to_underlying(SQ_NONE))
           | std::views::transform([](const auto &it) -> Square { return static_cast<Square>(it); });
}

inline constexpr auto GetAllSquaresCrossRange()
{
    return std::views::cartesian_product(GetAllSquaresRange(), GetAllSquaresRange());
}

inline auto GetAllFilesRange()
{
    return std::views::iota(std::to_underlying(FILE_A), std::to_underlying(FILE_NONE))
           | std::views::transform([](const auto &it) -> File { return static_cast<File>(it); });
}

inline auto GetAllRanksRange()
{
    return std::views::iota(std::to_underlying(RANK_1), std::to_underlying(RANK_NONE))
           | std::views::transform([](const auto &it) -> Rank { return static_cast<Rank>(it); });
}

////
//// Prototypes
////

extern File file_from_char(const char c);
extern char file_to_char(const File f);
extern Rank rank_from_char(const char c);
extern char rank_to_char(const Rank r);
extern Square square_from_string(const std::string &str);
extern const std::string square_to_string(const Square s);

extern bool file_is_ok(const File f);
extern bool rank_is_ok(const Rank r);
extern bool square_is_ok(const Square s);

} // namespace Glaurung

#endif // !defined(SQUARE_H_INCLUDED)
