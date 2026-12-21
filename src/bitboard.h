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

#include "piece.h"
#if !defined(BITBOARD_H_INCLUDED)
#define BITBOARD_H_INCLUDED

////
//// Includes
////

#include "direction.h"
#include "square.h"
#include <vector>

namespace Glaurung {

////
//// Defines
////

//#define USE_COMPACT_ROOK_ATTACKS
//#define USE_32BIT_ATTACKS

////
//// Types
////

typedef std::uint64_t Bitboard;

////
//// Constants and variables
////

inline constexpr Bitboard EmptyBoardBB = 0ULL;

inline constexpr Bitboard WhiteSquaresBB = 0x55AA55AA55AA55AAULL;
inline constexpr Bitboard BlackSquaresBB = 0xAA55AA55AA55AA55ULL;

inline constexpr std::array<Bitboard, 2> SquaresByColorBB{BlackSquaresBB, WhiteSquaresBB};

inline constexpr Bitboard FileABB = 0x0101010101010101ULL;
inline constexpr Bitboard FileBBB = 0x0202020202020202ULL;
inline constexpr Bitboard FileCBB = 0x0404040404040404ULL;
inline constexpr Bitboard FileDBB = 0x0808080808080808ULL;
inline constexpr Bitboard FileEBB = 0x1010101010101010ULL;
inline constexpr Bitboard FileFBB = 0x2020202020202020ULL;
inline constexpr Bitboard FileGBB = 0x4040404040404040ULL;
inline constexpr Bitboard FileHBB = 0x8080808080808080ULL;

inline constexpr std::array<Bitboard, 8>
    FileBB{FileABB, FileBBB, FileCBB, FileDBB, FileEBB, FileFBB, FileGBB, FileHBB};

inline constexpr std::array<Bitboard, 8> NeighboringFilesBB{FileBBB,
                                                            FileABB | FileCBB,
                                                            FileBBB | FileDBB,
                                                            FileCBB | FileEBB,
                                                            FileDBB | FileFBB,
                                                            FileEBB | FileGBB,
                                                            FileFBB | FileHBB,
                                                            FileGBB};

inline constexpr std::array<Bitboard, 8> ThisAndNeighboringFilesBB{{FileABB | FileBBB,
                                                                    FileABB | FileBBB | FileCBB,
                                                                    FileBBB | FileCBB | FileDBB,
                                                                    FileCBB | FileDBB | FileEBB,
                                                                    FileDBB | FileEBB | FileFBB,
                                                                    FileEBB | FileFBB | FileGBB,
                                                                    FileFBB | FileGBB | FileHBB,
                                                                    FileGBB | FileHBB}};

inline constexpr Bitboard Rank1BB = 0xFFULL;
inline constexpr Bitboard Rank2BB = 0xFF00ULL;
inline constexpr Bitboard Rank3BB = 0xFF0000ULL;
inline constexpr Bitboard Rank4BB = 0xFF000000ULL;
inline constexpr Bitboard Rank5BB = 0xFF00000000ULL;
inline constexpr Bitboard Rank6BB = 0xFF0000000000ULL;
inline constexpr Bitboard Rank7BB = 0xFF000000000000ULL;
inline constexpr Bitboard Rank8BB = 0xFF00000000000000ULL;

inline constexpr std::array<Bitboard, 8>
    RankBB{Rank1BB, Rank2BB, Rank3BB, Rank4BB, Rank5BB, Rank6BB, Rank7BB, Rank8BB};

inline constexpr std::array<std::array<Bitboard, 8>, 2> RelativeRankBB{
    {{Rank1BB, Rank2BB, Rank3BB, Rank4BB, Rank5BB, Rank6BB, Rank7BB, Rank8BB},
     {Rank8BB, Rank7BB, Rank6BB, Rank5BB, Rank4BB, Rank3BB, Rank2BB, Rank1BB}}};

inline constexpr std::array<std::array<Bitboard, 8>, 2> InFrontBB{
    {{Rank2BB | Rank3BB | Rank4BB | Rank5BB | Rank6BB | Rank7BB | Rank8BB,
      Rank3BB | Rank4BB | Rank5BB | Rank6BB | Rank7BB | Rank8BB,
      Rank4BB | Rank5BB | Rank6BB | Rank7BB | Rank8BB,
      Rank5BB | Rank6BB | Rank7BB | Rank8BB,
      Rank6BB | Rank7BB | Rank8BB,
      Rank7BB | Rank8BB,
      Rank8BB,
      EmptyBoardBB},
     {EmptyBoardBB,
      Rank1BB,
      Rank2BB | Rank1BB,
      Rank3BB | Rank2BB | Rank1BB,
      Rank4BB | Rank3BB | Rank2BB | Rank1BB,
      Rank5BB | Rank4BB | Rank3BB | Rank2BB | Rank1BB,
      Rank6BB | Rank5BB | Rank4BB | Rank3BB | Rank2BB | Rank1BB,
      Rank7BB | Rank6BB | Rank5BB | Rank4BB | Rank3BB | Rank2BB | Rank1BB}}};

inline constexpr std::array<Bitboard, 64> SetMaskBB{[]() {
    std::array<Bitboard, 64> result{};
    std::ranges::for_each(result | std::views::enumerate, [](auto &&it) {
        auto &[index, mask] = it;
        mask = (1ULL << index);
    });
    return result;
}()};

inline constexpr std::array<Bitboard, 64> ClearMaskBB{[]() {
    std::array<Bitboard, 64> result{SetMaskBB};
    std::ranges::for_each(result, [](auto &it) { it = ~it; });
    return result;
}()};

#if defined(USE_COMPACT_ROOK_ATTACKS)
extern Bitboard RankAttacks[8][64], FileAttacks[8][64];
#else
extern const uint64_t RMult[64];
extern const int RShift[64];
extern Bitboard RMask[64];
extern int RAttackIndex[64];
extern Bitboard RAttacks[0x19000];
#endif // defined(USE_COMPACT_ROOK_ATTACKS)

extern const uint64_t BMult[64];
extern const int BShift[64];
extern Bitboard BMask[64];
extern int BAttackIndex[64];
extern Bitboard BAttacks[0x1480];

////
//// Inline functions
////

/// Functions for testing whether a given bit is set in a bitboard, and for
/// setting and clearing bits.

inline constexpr Bitboard set_mask_bb(const Square s)
{
    //  return 1ULL << s;
    return SetMaskBB[s];
}

inline Bitboard clear_mask_bb(const Square s)
{
    //  return ~set_mask_bb(s);
    return ClearMaskBB[s];
}

inline Bitboard bit_is_set(const Bitboard b, const Square s)
{
    return b & set_mask_bb(s);
}

inline constexpr void set_bit(Bitboard *b, const Square s)
{
    *b |= set_mask_bb(s);
}

inline void clear_bit(Bitboard *b, const Square s)
{
    *b &= clear_mask_bb(s);
}

inline constexpr std::array<std::array<Bitboard, 8>, 64> RayBB{[]() {
    std::array<std::array<Bitboard, 8>, 64> result{};
    for (const auto [rayStartSquare, rayIndex] :
         std::views::cartesian_product(GetAllSquaresRange(), GetAllQueenAttackRaysRange())) {
        const auto rayDirection{queenAttackRayNeighborSquareCoordinates[rayIndex]};
        const File startFile{square_file(rayStartSquare)};
        const Rank startRank{square_rank(rayStartSquare)};
        Bitboard bits{};
        File nextFile{startFile};
        Rank nextRank{startRank};
        while ((static_cast<std::int8_t>(nextFile) + rayDirection.first >= 0)
               && (static_cast<std::int8_t>(nextFile) + rayDirection.first < 8)
               && (static_cast<std::int8_t>(nextRank) + rayDirection.second >= 0)
               && (static_cast<std::int8_t>(nextRank) + rayDirection.second < 8)) {
            nextFile = nextFile + rayDirection.first;
            nextRank = nextRank + rayDirection.second;
            set_bit(&bits, make_square(nextFile, nextRank));
        }
        result[rayStartSquare][rayIndex] = bits;
    }
    return result;
}()};

inline constexpr std::array<std::array<Bitboard, 64>, 16> StepAttackBB{[]() {
    std::array<std::array<Bitboard, 64>, 16> result{};

    const std::array<std::vector<std::pair<squareDeltaType, squareDeltaType>>, 16> steps{[]() {
        std::array<std::vector<std::pair<squareDeltaType, squareDeltaType>>, 16> stepsResult;
        stepsResult[Piece::WP] = {{-1, 1}, {1, 1}};
        stepsResult[Piece::WN]
            = {{1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}};
        stepsResult[Piece::WB] = {{1, 1}, {1, -1}, {-1, -1}, {-1, 1}};
        stepsResult[Piece::WR] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};
        stepsResult[Piece::WQ].append_range(stepsResult[Piece::WB]);
        stepsResult[Piece::WQ].append_range(stepsResult[Piece::WR]);
        stepsResult[Piece::WK] = stepsResult[Piece::WQ];
        stepsResult[Piece::BP] = {{-1, -1}, {1, -1}};
        stepsResult[Piece::BN] = stepsResult[Piece::WN];
        stepsResult[Piece::BB] = stepsResult[Piece::WB];
        stepsResult[Piece::BR] = stepsResult[Piece::WR];
        stepsResult[Piece::BQ] = stepsResult[Piece::WQ];
        stepsResult[Piece::BK] = stepsResult[Piece::WK];
        return stepsResult;
    }()};

    for (const auto [moveStartSquare, pieceType, color] :
         std::views::cartesian_product(GetAllSquaresRange(),
                                       GetAllPieceTypesRange(),
                                       GetAllColorsRange())) {
        Bitboard bits{};
        const auto startFile{square_file(moveStartSquare)};
        const auto startRank{square_rank(moveStartSquare)};
        const auto piece{piece_of_color_and_type(color, pieceType)};
        for (const auto &step : steps[piece]) {
            if ((static_cast<std::int8_t>(startFile) + step.first >= 0)
                && (static_cast<std::int8_t>(startFile) + step.first < 8)
                && (static_cast<std::int8_t>(startRank) + step.second >= 0)
                && (static_cast<std::int8_t>(startRank) + step.second < 8)) {
                set_bit(&bits, make_square(startFile + step.first, startRank + step.second));
            }
        }
        result[piece][moveStartSquare] = bits;
    }

    return result;
}()};

inline constexpr std::array<Bitboard, 64> BishopPseudoAttacks{[]() {
    std::array<Bitboard, 64> result{};
    for (const auto s : GetAllSquaresRange()) {
        result[s] = RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_NE]
                    | RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_SW]
                    | RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_NW]
                    | RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_SE];
    }
    return result;
}()};

inline constexpr std::array<Bitboard, 64> RookPseudoAttacks{[]() {
    std::array<Bitboard, 64> result{};
    for (const auto s : GetAllSquaresRange()) {
        result[s] = RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_E]
                    | RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_W]
                    | RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_N]
                    | RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_S];
    }
    return result;
}()};

inline constexpr std::array<Bitboard, 64> QueenPseudoAttacks{[]() {
    std::array<Bitboard, 64> result{};
    for (const auto s : GetAllSquaresRange()) {
        result[s] = RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_E]
                    | RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_W]
                    | RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_N]
                    | RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_S]
                    | RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_NE]
                    | RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_SW]
                    | RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_NW]
                    | RayBB[s][queenAttackRay::QUEEN_ATTACK_RAY_SE];
    }
    return result;
}()};

inline constexpr std::array<std::array<Bitboard, 64>, 64> BetweenBB{[]() {
    std::array<std::array<Bitboard, 64>, 64> result{};
    for (const auto &[s1, s2] : GetAllSquaresCrossRange()) {
        result[s1][s2] = EmptyBoardBB;
        const queenAttackRay d{signed_direction_between_squares(s1, s2)};
        if (d != queenAttackRay::QUEEN_ATTACK_RAY_NONE) {
            const auto startFile{square_file(s1)};
            const auto startRank{square_rank(s1)};
            const auto rayDirection{queenAttackRayNeighborSquareCoordinates[d]};
            File nextFile{startFile};
            Rank nextRank{startRank};
            Bitboard bits{EmptyBoardBB};
            while ((static_cast<std::int8_t>(nextFile) + rayDirection.first >= 0)
                   && (static_cast<std::int8_t>(nextFile) + rayDirection.first < 8)
                   && (static_cast<std::int8_t>(nextRank) + rayDirection.second >= 0)
                   && (static_cast<std::int8_t>(nextRank) + rayDirection.second < 8)) {
                nextFile = nextFile + rayDirection.first;
                nextRank = nextRank + rayDirection.second;
                const auto nextSquare{make_square(nextFile, nextRank)};
                if (nextSquare == s2) {
                    break;
                }
                set_bit(&bits, nextSquare);
            }
            result[s1][s2] = bits;
        }
    }
    return result;
}()};

/// rank_bb() and file_bb() gives a bitboard containing all squares on a given
/// file or rank.  It is also possible to pass a square as input to these
/// functions.

inline Bitboard rank_bb(const Rank r)
{
    return RankBB[r];
}

inline Bitboard rank_bb(const Square s)
{
    return rank_bb(square_rank(s));
}

inline Bitboard file_bb(const File f)
{
    return FileBB[f];
}

inline Bitboard file_bb(const Square s)
{
    return file_bb(square_file(s));
}

/// neighboring_files_bb takes a file or a square as input, and returns a
/// bitboard representing all squares on the neighboring files.

inline constexpr Bitboard neighboring_files_bb(const File f)
{
    return NeighboringFilesBB[f];
}

inline constexpr Bitboard neighboring_files_bb(const Square s)
{
    return neighboring_files_bb(square_file(s));
}

/// this_and_neighboring_files_bb takes a file or a square as input, and
/// returns a bitboard representing all squares on the given and neighboring
/// files.

inline constexpr Bitboard this_and_neighboring_files_bb(const File f)
{
    return ThisAndNeighboringFilesBB[f];
}

inline constexpr Bitboard this_and_neighboring_files_bb(const Square s)
{
    return this_and_neighboring_files_bb(square_file(s));
}

/// relative_rank_bb() takes a color and a rank as input, and returns a bitboard
/// representing all squares on the given rank from the given color's point of
/// view.  For instance, relative_rank_bb(WHITE, 7) gives all squares on the
/// 7th rank, while relative_rank_bb(BLACK, 7) gives all squares on the 2nd
/// rank.

inline Bitboard relative_rank_bb(const Color c, const Rank r)
{
    return RelativeRankBB[std::to_underlying(c)][r];
}

/// in_front_bb() takes a color and a rank or square as input, and returns a
/// bitboard representing all the squares on all ranks in front of the rank
/// (or square), from the given color's point of view.  For instance,
/// in_front_bb(WHITE, RANK_5) will give all squares on ranks 6, 7 and 8, while
/// in_front_bb(BLACK, SQ_D3) will give all squares on ranks 1 and 2.

inline constexpr Bitboard in_front_bb(const Color c, const Rank r)
{
    return InFrontBB[std::to_underlying(c)][r];
}

inline constexpr Bitboard in_front_bb(const Color c, const Square s)
{
    return in_front_bb(c, square_rank(s));
}

inline constexpr std::array<std::array<Bitboard, 64>, 2> PassedPawnMask{[]() {
    std::array<std::array<Bitboard, 64>, 2> result{};
    for (const auto [c, s] :
         std::views::cartesian_product(GetAllColorsRange(), GetAllSquaresRange())) {
        result[std::to_underlying(c)][s] = in_front_bb(c, s) & this_and_neighboring_files_bb(s);
    }
    return result;
}()};

inline constexpr std::array<std::array<Bitboard, 64>, 2> OutpostMask{[]() {
    std::array<std::array<Bitboard, 64>, 2> result{};
    for (const auto [c, s] :
         std::views::cartesian_product(GetAllColorsRange(), GetAllSquaresRange())) {
        result[std::to_underlying(c)][s] = in_front_bb(c, s) & neighboring_files_bb(s);
    }
    return result;
}()};

/// ray_bb() gives a bitboard representing all squares along the ray in a
/// given direction from a given square.

inline Bitboard ray_bb(const Square s, const queenAttackRay d)
{
    return RayBB[s][d];
}

/// Functions for computing sliding attack bitboards.  rook_attacks_bb(),
/// bishop_attacks_bb() and queen_attacks_bb() all take a square and a
/// bitboard of occupied squares as input, and return a bitboard representing
/// all squares attacked by a rook, bishop or queen on the given square.

#if defined(USE_COMPACT_ROOK_ATTACKS)

inline Bitboard file_attacks_bb(Square s, Bitboard blockers)
{
    Bitboard b = (blockers >> square_file(s)) & 0x01010101010100ULL;
    return FileAttacks[square_rank(s)][(b * 0xd6e8802041d0c441ULL) >> 58] & file_bb(s);
}

inline Bitboard rank_attacks_bb(Square s, Bitboard blockers)
{
    Bitboard b = (blockers >> ((s & 56) + 1)) & 63;
    return RankAttacks[square_file(s)][b] & rank_bb(s);
}

inline Bitboard rook_attacks_bb(Square s, Bitboard blockers)
{
    return file_attacks_bb(s, blockers) | rank_attacks_bb(s, blockers);
}

#elif defined(USE_32BIT_ATTACKS)

inline Bitboard rook_attacks_bb(Square s, Bitboard blockers)
{
    Bitboard b = blockers & RMask[s];
    return RAttacks[RAttackIndex[s]
                    + (unsigned(int(b) * int(RMult[s]) ^ int(b >> 32) * int(RMult[s] >> 32))
                       >> RShift[s])];
}

#else

inline Bitboard rook_attacks_bb(const Square s, const Bitboard blockers)
{
    Bitboard b = blockers & RMask[s];
    return RAttacks[RAttackIndex[s] + ((b * RMult[s]) >> RShift[s])];
}

#endif

#if defined(USE_32BIT_ATTACKS)

inline Bitboard bishop_attacks_bb(Square s, Bitboard blockers)
{
    Bitboard b = blockers & BMask[s];
    return BAttacks[BAttackIndex[s]
                    + (unsigned(int(b) * int(BMult[s]) ^ int(b >> 32) * int(BMult[s] >> 32))
                       >> BShift[s])];
}

#else // defined(USE_32BIT_ATTACKS)

inline Bitboard bishop_attacks_bb(const Square s, const Bitboard blockers)
{
    Bitboard b = blockers & BMask[s];
    return BAttacks[BAttackIndex[s] + ((b * BMult[s]) >> BShift[s])];
}

#endif // defined(USE_32BIT_ATTACKS)

inline Bitboard queen_attacks_bb(const Square s, const Bitboard blockers)
{
    return rook_attacks_bb(s, blockers) | bishop_attacks_bb(s, blockers);
}

/// squares_between returns a bitboard representing all squares between
/// two squares.  For instance, squares_between(SQ_C4, SQ_F7) returns a
/// bitboard with the bits for square d5 and e6 set.  If s1 and s2 are not
/// on the same line, file or diagonal, EmptyBoardBB is returned.

inline Bitboard squares_between(const Square s1, const Square s2)
{
    return BetweenBB[s1][s2];
}

/// squares_in_front_of takes a color and a square as input, and returns a
/// bitboard representing all squares along the line in front of the square,
/// from the point of view of the given color.  For instance,
/// squares_in_front_of(BLACK, SQ_E4) returns a bitboard with the squares
/// e3, e2 and e1 set.

inline Bitboard squares_in_front_of(const Color c, const Square s)
{
    return in_front_bb(c, s) & file_bb(s);
}

/// squares_behind is similar to squares_in_front, but returns the squares
/// behind the square instead of in front of the square.

inline Bitboard squares_behind(const Color c, const Square s)
{
    return in_front_bb(opposite_color(c), s) & file_bb(s);
}

/// passed_pawn_mask takes a color and a square as input, and returns a
/// bitboard mask which can be used to test if a pawn of the given color on
/// the given square is a passed pawn.

inline Bitboard passed_pawn_mask(const Color c, const Square s)
{
    return PassedPawnMask[std::to_underlying(c)][s];
}

/// outpost_mask takes a color and a square as input, and returns a bitboard
/// mask which can be used to test whether a piece on the square can possibly
/// be driven away by an enemy pawn.

inline Bitboard outpost_mask(const Color c, const Square s)
{
    return OutpostMask[std::to_underlying(c)][s];
}

/// isolated_pawn_mask takes a square as input, and returns a bitboard mask
/// which can be used to test whether a pawn on the given square is isolated.

inline Bitboard isolated_pawn_mask(const Square s)
{
    return neighboring_files_bb(s);
}

inline std::vector<Square> GetAllFlaggedSquares(const Bitboard &b)
{
    std::vector<Square> result;
    auto bTmp{b};
    while (bTmp) {
        result.push_back(static_cast<Square>(std::countr_zero(bTmp)));
        bTmp &= (bTmp - 1);
    };
    return result;
}

////
//// Prototypes
////

extern void print_bitboard(Bitboard b);
extern void init_bitboards();

} // namespace Glaurung

#endif // !defined(BITBOARD_H_INCLUDED)
