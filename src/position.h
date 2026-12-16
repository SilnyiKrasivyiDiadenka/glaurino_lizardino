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

#if !defined(POSITION_H_INCLUDED)
#define POSITION_H_INCLUDED

////
//// Includes
////

#include "bitboard.h"
#include "color.h"
#include "direction.h"
#include "glaurino_lizardino/move/imove.h"
#include "phase.h"
#include "piece.h"
#include "square.h"
#include "types.h"
#include "value.h"
#include <array>
#include <memory>
#include <string>

namespace Glaurung {

////
//// Constants
////

/// FEN string for the initial position:
const std::string StartPosition = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

/// Maximum number of plies per game (220 should be enough, because the
/// maximum search depth is 100, and during position setup we reset the
/// move counter for every non-reversible move):
const int MaxGameLength = 220;

////
//// Types
////

/// Castle rights, encoded as bit fields:

enum CastleRights : std::uint8_t {
    NO_CASTLES = 0b000,
    WHITE_OO = 0b0001,
    BLACK_OO = 0b0010,
    WHITE_OOO = 0b0100,
    BLACK_OOO = 0b1000,
    ALL_CASTLES = 0b1111
};

inline CastleRights operator^(const CastleRights &lhs, const CastleRights &rhs)
{
    using Underlying = std::underlying_type_t<CastleRights>;
    return static_cast<CastleRights>(static_cast<Underlying>(lhs) ^ static_cast<Underlying>(rhs));
}

inline CastleRights operator|(const CastleRights &lhs, const CastleRights &rhs)
{
    using Underlying = std::underlying_type_t<CastleRights>;
    return static_cast<CastleRights>(static_cast<Underlying>(lhs) | static_cast<Underlying>(rhs));
}

inline CastleRights &operator^=(CastleRights &lhs, const CastleRights &rhs)
{
    using Underlying = std::underlying_type_t<CastleRights>;
    lhs = static_cast<CastleRights>(static_cast<Underlying>(lhs) ^ static_cast<Underlying>(rhs));
    return lhs;
}

inline CastleRights &operator&=(CastleRights &lhs, const CastleRights &rhs)
{
    using Underlying = std::underlying_type_t<CastleRights>;
    lhs = static_cast<CastleRights>(static_cast<Underlying>(lhs) & static_cast<Underlying>(rhs));
    return lhs;
}

inline CastleRights &operator|=(CastleRights &lhs, const CastleRights &rhs)
{
    using Underlying = std::underlying_type_t<CastleRights>;
    lhs = static_cast<CastleRights>(static_cast<Underlying>(lhs) | static_cast<Underlying>(rhs));
    return lhs;
}

/// The position data structure.  A position consists of the following data:
///
///    * For each piece type, a bitboard representing the squares occupied
///      by pieces of that type.
///    * For each color, a bitboard representing the squares occupiecd by
///      pieces of that color.
///    * A bitboard of all occupied squares.
///    * A bitboard of all checking pieces.
///    * A 64-entry array of pieces, indexed by the squares of the board.
///    * The current side to move.
///    * Information about the castling rights for both sides.
///    * The initial files of the kings and both pairs of rooks.  This is
///      used to implement the Chess960 castling rules.
///    * The en passant square (which is SQ_NONE if no en passant capture is
///      possible).
///    * The squares of the kings for both sides.
///    * The last move played.
///    * Hash keys for the position itself, the current pawn structure, and
///      the current material situation.
///    * Hash keys for all previous positions in the game (for detecting
///      repetition draws.
///    * A counter for detecting 50 move rule draws.

class Position
{
    friend class MaterialInfo;

public:
    struct materialKey
    {
        std::uint8_t whitePawnsCount{0};
        std::uint8_t whiteKnightsCount{0};
        std::uint8_t whiteBishopsCount{0};
        std::uint8_t whiteRooksCount{0};
        std::uint8_t whiteQueensCount{0};
        std::uint8_t blackPawnsCount{0};
        std::uint8_t blackKnightsCount{0};
        std::uint8_t blackBishopsCount{0};
        std::uint8_t blackRooksCount{0};
        std::uint8_t blackQueensCount{0};

        auto operator<=>(const materialKey &other) const = default;
        bool operator==(const materialKey &other) const = default;
    };

    struct materialKeyHash
    {
        std::uint64_t operator()(const materialKey &key) const
        {
            struct
            {
                std::uint64_t whitePawnsCount : 6 {0};
                std::uint64_t whiteKnightsCount : 6 {0};
                std::uint64_t whiteBishopsCount : 6 {0};
                std::uint64_t whiteRooksCount : 6 {0};
                std::uint64_t whiteQueensCount : 6 {0};
                std::uint64_t blackPawnsCount : 6 {0};
                std::uint64_t blackKnightsCount : 6 {0};
                std::uint64_t blackBishopsCount : 6 {0};
                std::uint64_t blackRooksCount : 6 {0};
                std::uint64_t blackQueensCount : 6 {0};
            } materialKeyBits{.whitePawnsCount = key.whitePawnsCount,
                              .whiteKnightsCount = key.whiteKnightsCount,
                              .whiteBishopsCount = key.whiteBishopsCount,
                              .whiteRooksCount = key.whiteRooksCount,
                              .whiteQueensCount = key.whiteQueensCount,
                              .blackPawnsCount = key.blackPawnsCount,
                              .blackKnightsCount = key.blackKnightsCount,
                              .blackBishopsCount = key.blackBishopsCount,
                              .blackRooksCount = key.blackRooksCount,
                              .blackQueensCount = key.blackQueensCount};
            return std::bit_cast<std::uint64_t>(materialKeyBits);
        }
    };

    // Constructors
    Position() = default;
    Position(const Position &pos) = default;
    Position(const std::string &fen);

    // Text input/output
    void from_fen(const std::string &fen);
    const std::string to_fen() const;
    void print() const;

    // Copying
    std::unique_ptr<Position> clone() const;
    std::unique_ptr<Position> clone_flipped() const;

    // The piece on a given square
    Piece piece_on(Square s) const;
    PieceType type_of_piece_on(Square s) const;
    Color color_of_piece_on(Square s) const;
    bool square_is_empty(Square s) const;
    bool square_is_occupied(Square s) const;
    Value midgame_value_of_piece_on(Square s) const;
    Value endgame_value_of_piece_on(Square s) const;

    // Side to move
    Color side_to_move() const;

    // Bitboard representation of the position
    Bitboard empty_squares() const;
    Bitboard occupied_squares() const;
    Bitboard pieces_of_color(const Color c) const;
    Bitboard pieces_of_type(const PieceType pt) const;
    Bitboard pieces_of_color_and_type(const Color c, const PieceType pt) const;
    Bitboard pawns() const;
    Bitboard knights() const;
    Bitboard bishops() const;
    Bitboard rooks() const;
    Bitboard queens() const;
    Bitboard kings() const;
    Bitboard rooks_and_queens() const;
    Bitboard bishops_and_queens() const;
    Bitboard sliders() const;
    Bitboard pawns(const Color c) const;
    Bitboard knights(const Color c) const;
    Bitboard bishops(const Color c) const;
    Bitboard rooks(const Color c) const;
    Bitboard queens(const Color c) const;
    Bitboard kings(const Color c) const;
    Bitboard rooks_and_queens(const Color c) const;
    Bitboard bishops_and_queens(const Color c) const;
    Bitboard sliders_of_color(const Color c) const;

    // Number of pieces of each color and type
    int piece_count(const Color c, const PieceType pt) const;
    int pawn_count(const Color c) const;
    int knight_count(const Color c) const;
    int bishop_count(const Color c) const;
    int rook_count(const Color c) const;
    int queen_count(const Color c) const;

    // The en passant square:
    Square ep_square() const;

    // Current king position for each color
    Square king_square(const Color c) const;

    // Castling rights.
    CastleRights castle_rights() const;
    bool can_castle_kingside(const Color c) const;
    bool can_castle_queenside(const Color c) const;
    bool can_castle(const Color c) const;
    Square initial_kr_square(const Color c) const;
    Square initial_qr_square(const Color c) const;

    // Attack bitboards
    Bitboard pawn_attacks(const Color c, const Square s) const;
    Bitboard white_pawn_attacks(const Square s) const;
    Bitboard black_pawn_attacks(const Square s) const;
    Bitboard knight_attacks(const Square s) const;
    Bitboard bishop_attacks(const Square s) const;
    Bitboard rook_attacks(const Square s) const;
    Bitboard queen_attacks(const Square s) const;
    Bitboard king_attacks(const Square s) const;

    // Bitboards for pinned pieces and discovered check candidates
    Bitboard discovered_check_candidates(const Color c) const;
    Bitboard pinned_pieces(const Color c) const;

    // Checking pieces
    Bitboard checkers() const;

    // Piece lists:
    Square piece_list(const Color c, const PieceType pt, const int index) const;
    Square pawn_list(const Color c, const int index) const;
    Square knight_list(const Color c, const int index) const;
    Square bishop_list(const Color c, const int index) const;
    Square rook_list(const Color c, const int index) const;
    Square queen_list(const Color c, const int index) const;

    // Attack information for a given square
    bool square_is_attacked(const Square s, const Color c) const;
    Bitboard attacks_to(const Square s) const;
    Bitboard attacks_to(const Square s, const Color c) const;
    bool is_check() const;
    bool piece_attacks_square(const Square f, const Square t) const;
    bool white_pawn_attacks_square(const Square f, const Square t) const;
    bool black_pawn_attacks_square(const Square f, const Square t) const;
    bool knight_attacks_square(const Square f, const Square t) const;
    bool bishop_attacks_square(const Square f, const Square t) const;
    bool rook_attacks_square(const Square f, const Square t) const;
    bool queen_attacks_square(const Square f, const Square t) const;
    bool king_attacks_square(const Square f, const Square t) const;

    // Properties of moves
    bool move_is_legal(const IMove &m) const;
    bool move_is_legal(const IMove &m, const Bitboard pinned) const;
    bool move_is_check(const IMove &m) const;
    bool move_is_check(const IMove &m, const Bitboard dcCandidates) const;
    bool move_is_capture(const IMove &m) const;
    bool move_is_pawn_push_to_7th(const IMove &m) const;
    bool move_is_passed_pawn_push(const IMove &m) const;
    bool move_was_passed_pawn_push(const IMove &m) const;
    bool move_attacks_square(const IMove &m, const Square s) const;

    // Information about pawns
    bool pawn_is_passed(const Color c, const Square s) const;
    bool pawn_is_isolated(const Color c, const Square s) const;
    bool pawn_is_doubled(const Color c, const Square s) const;

    // Open and half-open files
    bool file_is_open(const File f) const;
    bool file_is_half_open(const Color c, const File f) const;

    // Weak squares
    bool square_is_weak(const Square s, const Color c) const;

    // Doing moves
    void do_move(const IMove &m);
    void do_move(const IMove &m, const Bitboard dcCandidates);
    void do_null_move();

    // Static exchange evaluation
    int see(const Square from, const Square to) const;
    int see(const IMove &m) const;

    // Accessing material key
    materialKey get_material_key() const;

    // Incremental evaluation
    Value mg_value() const;
    Value eg_value() const;
    Value non_pawn_material(const Color c) const;
    Phase game_phase() const;

    // Game termination checks
    bool is_mate();
    bool is_draw() const;

    // Check if one side threatens a mate in one
    bool has_mate_threat(const Color c) const;

    // Number of plies since the last non-reversible move
    int rule_50_counter() const;

    // Other properties of the position
    bool opposite_colored_bishops() const;
    bool has_pawn_on_7th(const Color c) const;

    // Reset the gamePly variable to 0
    void reset_game_ply();

    // Position consistency check, for debugging
    bool is_ok() const;

    // Static member functions:
    static void init_piece_square_tables();

private:
    // Initialization helper functions (used while setting up a position)
    void clear();
    void put_piece(const Piece p, const Square s);
    void allow_oo(const Color c);
    void allow_ooo(const Color c);

    // Helper functions for doing and undoing moves
    void do_castle_move(const IMove &m);
    void do_promotion_move(const IMove &m);
    void do_ep_move(const IMove &m);
    void find_checkers();
    // Computing incremental evaluation scores and material counts
    Value mg_pst(const Color c, const PieceType pt, const Square s) const;
    Value eg_pst(const Color c, const PieceType pt, const Square s) const;
    Value compute_mg_value() const;
    Value compute_eg_value() const;
    Value compute_non_pawn_material(const Color c) const;

    // Bitboards
    std::array<Bitboard, 2> byColorBB{};
    std::array<Bitboard, 8> byTypeBB{};
    Bitboard checkersBB{};

    // Board
    std::array<Piece, 64> board{};

    // Piece counts
    std::array<std::array<int, 8>, 2> pieceCount{}; // [color][pieceType]

    // Piece lists
    std::array<std::array<std::array<Square, 16>, 8>, 2> pieceList{}; // [color][pieceType][index]
    std::array<int, 64> index{};

    // Other info
    Color sideToMove{};
    CastleRights castleRights{};
    File initialKFile{};
    File initialKRFile{};
    File initialQRFile{};
    Square epSquare{};
    std::array<Square, 2> kingSquare{};
    MoveHolder lastMove;
    std::array<Key, MaxGameLength> history{};
    int rule50{};
    int gamePly{};
    Value mgValue{VALUE_NONE};
    Value egValue{VALUE_NONE};
    std::array<Value, 2> npMaterial{};

    // Static variables
    static CastleRights castleRightsMask[64];
    static Value MgPieceSquareTable[16][64];
    static Value EgPieceSquareTable[16][64];
};

////
//// Inline functions
////

inline Piece Position::piece_on(Square s) const
{
    return board[s];
}

inline Color Position::color_of_piece_on(Square s) const
{
    return color_of_piece(this->piece_on(s));
}

inline PieceType Position::type_of_piece_on(Square s) const
{
    return type_of_piece(this->piece_on(s));
}

inline bool Position::square_is_empty(Square s) const
{
    return this->piece_on(s) == EMPTY;
}

inline bool Position::square_is_occupied(Square s) const
{
    return !this->square_is_empty(s);
}

inline Value Position::midgame_value_of_piece_on(Square s) const
{
    return piece_value_midgame(this->piece_on(s));
}

inline Value Position::endgame_value_of_piece_on(Square s) const
{
    return piece_value_endgame(this->piece_on(s));
}

inline Color Position::side_to_move() const
{
    return sideToMove;
}

inline Bitboard Position::occupied_squares() const
{
    return byTypeBB[0];
}

inline Bitboard Position::empty_squares() const
{
    return ~(this->occupied_squares());
}

inline Bitboard Position::pieces_of_color(const Color c) const
{
    return byColorBB[std::to_underlying(c)];
}

inline Bitboard Position::pieces_of_type(const PieceType pt) const
{
    return byTypeBB[pt];
}

inline Bitboard Position::pieces_of_color_and_type(const Color c, const PieceType pt) const
{
    return this->pieces_of_color(c) & this->pieces_of_type(pt);
}

inline Bitboard Position::pawns() const
{
    return this->pieces_of_type(PAWN);
}

inline Bitboard Position::knights() const
{
    return this->pieces_of_type(KNIGHT);
}

inline Bitboard Position::bishops() const
{
    return this->pieces_of_type(BISHOP);
}

inline Bitboard Position::rooks() const
{
    return this->pieces_of_type(ROOK);
}

inline Bitboard Position::queens() const
{
    return this->pieces_of_type(QUEEN);
}

inline Bitboard Position::kings() const
{
    return this->pieces_of_type(KING);
}

inline Bitboard Position::rooks_and_queens() const
{
    return this->rooks() | this->queens();
}

inline Bitboard Position::bishops_and_queens() const
{
    return this->bishops() | this->queens();
}

inline Bitboard Position::sliders() const
{
    return this->bishops() | this->queens() | this->rooks();
}

inline Bitboard Position::pawns(const Color c) const
{
    return this->pieces_of_color_and_type(c, PAWN);
}

inline Bitboard Position::knights(const Color c) const
{
    return this->pieces_of_color_and_type(c, KNIGHT);
}

inline Bitboard Position::bishops(const Color c) const
{
    return this->pieces_of_color_and_type(c, BISHOP);
}

inline Bitboard Position::rooks(const Color c) const
{
    return this->pieces_of_color_and_type(c, ROOK);
}

inline Bitboard Position::queens(const Color c) const
{
    return this->pieces_of_color_and_type(c, QUEEN);
}

inline Bitboard Position::kings(const Color c) const
{
    return this->pieces_of_color_and_type(c, KING);
}

inline Bitboard Position::rooks_and_queens(const Color c) const
{
    return this->rooks_and_queens() & this->pieces_of_color(c);
}

inline Bitboard Position::bishops_and_queens(const Color c) const
{
    return this->bishops_and_queens() & this->pieces_of_color(c);
}

inline Bitboard Position::sliders_of_color(const Color c) const
{
    return this->sliders() & this->pieces_of_color(c);
}

inline int Position::piece_count(const Color c, const PieceType pt) const
{
    return pieceCount[std::to_underlying(c)][pt];
}

inline int Position::pawn_count(const Color c) const
{
    return this->piece_count(c, PAWN);
}

inline int Position::knight_count(const Color c) const
{
    return this->piece_count(c, KNIGHT);
}

inline int Position::bishop_count(const Color c) const
{
    return this->piece_count(c, BISHOP);
}

inline int Position::rook_count(const Color c) const
{
    return this->piece_count(c, ROOK);
}

inline int Position::queen_count(const Color c) const
{
    return this->piece_count(c, QUEEN);
}

inline Square Position::piece_list(const Color c, const PieceType pt, const int index) const
{
    return pieceList[std::to_underlying(c)][pt][index];
}

inline Square Position::pawn_list(const Color c, const int index) const
{
    return this->piece_list(c, PAWN, index);
}

inline Square Position::knight_list(const Color c, const int index) const
{
    return this->piece_list(c, KNIGHT, index);
}

inline Square Position::bishop_list(const Color c, const int index) const
{
    return this->piece_list(c, BISHOP, index);
}

inline Square Position::rook_list(const Color c, const int index) const
{
    return this->piece_list(c, ROOK, index);
}

inline Square Position::queen_list(const Color c, const int index) const
{
    return this->piece_list(c, QUEEN, index);
}

inline Square Position::ep_square() const
{
    return epSquare;
}

inline Square Position::king_square(const Color c) const
{
    return kingSquare[std::to_underlying(c)];
}

inline CastleRights Position::castle_rights() const
{
    return static_cast<CastleRights>(castleRights);
}

inline bool Position::can_castle_kingside(const Color side) const
{
    return castleRights & (1 + int(side));
}

inline bool Position::can_castle_queenside(const Color side) const
{
    return castleRights & (4 + 4 * int(side));
}

inline bool Position::can_castle(const Color side) const
{
    return can_castle_kingside(side) || can_castle_queenside(side);
}

inline Square Position::initial_kr_square(const Color c) const
{
    return relative_square(c, make_square(initialKRFile, RANK_1));
}

inline Square Position::initial_qr_square(const Color c) const
{
    return relative_square(c, make_square(initialQRFile, RANK_1));
}

inline Bitboard Position::pawn_attacks(const Color c, const Square s) const
{
    return StepAttackBB[pawn_of_color(c)][s];
}

inline Bitboard Position::white_pawn_attacks(const Square s) const
{
    return this->pawn_attacks(Color::WHITE, s);
}

inline Bitboard Position::black_pawn_attacks(const Square s) const
{
    return this->pawn_attacks(Color::BLACK, s);
}

inline Bitboard Position::knight_attacks(const Square s) const
{
    return StepAttackBB[KNIGHT][s];
}

inline Bitboard Position::rook_attacks(const Square s) const
{
    return rook_attacks_bb(s, this->occupied_squares());
}

inline Bitboard Position::bishop_attacks(const Square s) const
{
    return bishop_attacks_bb(s, this->occupied_squares());
}

inline Bitboard Position::queen_attacks(const Square s) const
{
    return this->rook_attacks(s) | this->bishop_attacks(s);
}

inline Bitboard Position::king_attacks(const Square s) const
{
    return StepAttackBB[KING][s];
}

inline Bitboard Position::checkers() const
{
    return checkersBB;
}

inline bool Position::is_check() const
{
    return this->checkers() != EmptyBoardBB;
}

inline bool Position::white_pawn_attacks_square(const Square f, const Square t) const
{
    return bit_is_set(this->white_pawn_attacks(f), t);
}

inline bool Position::black_pawn_attacks_square(const Square f, const Square t) const
{
    return bit_is_set(this->black_pawn_attacks(f), t);
}

inline bool Position::knight_attacks_square(const Square f, const Square t) const
{
    return bit_is_set(this->knight_attacks(f), t);
}

inline bool Position::bishop_attacks_square(const Square f, const Square t) const
{
    return bit_is_set(this->bishop_attacks(f), t);
}

inline bool Position::rook_attacks_square(const Square f, const Square t) const
{
    return bit_is_set(this->rook_attacks(f), t);
}

inline bool Position::queen_attacks_square(const Square f, const Square t) const
{
    return bit_is_set(this->queen_attacks(f), t);
}

inline bool Position::king_attacks_square(const Square f, const Square t) const
{
    return bit_is_set(this->king_attacks(f), t);
}

inline bool Position::pawn_is_passed(const Color c, const Square s) const
{
    return !(this->pawns(opposite_color(c)) & passed_pawn_mask(c, s));
}

inline bool Position::pawn_is_isolated(const Color c, const Square s) const
{
    return !(this->pawns(c) & neighboring_files_bb(s));
}

inline bool Position::pawn_is_doubled(const Color c, const Square s) const
{
    return this->pawns(c) & squares_behind(c, s);
}

inline bool Position::file_is_open(const File f) const
{
    return !(this->pawns() & file_bb(f));
}

inline bool Position::file_is_half_open(const Color c, const File f) const
{
    return !(this->pawns(c) & file_bb(f));
}

inline bool Position::square_is_weak(const Square s, const Color c) const
{
    return !(this->pawns(c) & outpost_mask(opposite_color(c), s));
}

inline Value Position::mg_pst(const Color c, const PieceType pt, const Square s) const
{
    return MgPieceSquareTable[piece_of_color_and_type(c, pt)][s];
}

inline Value Position::eg_pst(const Color c, const PieceType pt, const Square s) const
{
    return EgPieceSquareTable[piece_of_color_and_type(c, pt)][s];
}

inline Value Position::mg_value() const
{
    return mgValue;
}

inline Value Position::eg_value() const
{
    return egValue;
}

inline Value Position::non_pawn_material(const Color c) const
{
    return npMaterial[std::to_underlying(c)];
}

inline Phase Position::game_phase() const
{
    // The purpose of the Value(325) terms below is to make sure the difference
    // between MidgameLimit and EndgameLimit is a power of 2, which should make
    // the division at the end of the function a bit faster.

    static const Value MidgameLimit = 2 * QueenValueMidgame + 2 * RookValueMidgame
                                      + 6 * BishopValueMidgame + Value(325);
    static const Value EndgameLimit = 4 * RookValueMidgame - Value(325);
    Value npm = this->non_pawn_material(Color::WHITE) + this->non_pawn_material(Color::BLACK);

    if (npm >= MidgameLimit) {
        return PHASE_MIDGAME;
    } else if (npm <= EndgameLimit) {
        return PHASE_ENDGAME;
    } else {
        return Phase(((npm - EndgameLimit) * 128) / (MidgameLimit - EndgameLimit));
    }
}

inline bool Position::move_is_pawn_push_to_7th(const IMove &m) const
{
    Color c = side_to_move();
    return (piece_on(m.SquareFrom()) == pawn_of_color(c)) && (pawn_rank(c, m.SquareTo()) == RANK_7);
}

inline bool Position::move_is_passed_pawn_push(const IMove &m) const
{
    Color c = side_to_move();
    return (piece_on(m.SquareFrom()) == pawn_of_color(c)) && pawn_is_passed(c, m.SquareTo());
}

inline bool Position::move_was_passed_pawn_push(const IMove &m) const
{
    Color c = opposite_color(side_to_move());
    return (piece_on(m.SquareTo()) == pawn_of_color(c)) && pawn_is_passed(c, m.SquareTo());
}

inline int Position::rule_50_counter() const
{
    return rule50;
}

inline bool Position::opposite_colored_bishops() const
{
    return (bishop_count(Color::WHITE) == 1) && (bishop_count(Color::BLACK) == 1)
           && (square_color(bishop_list(Color::WHITE, 0))
               != square_color(bishop_list(Color::BLACK, 0)));
}

inline bool Position::has_pawn_on_7th(const Color c) const
{
    return pawns(c) & relative_rank_bb(c, RANK_7);
}

} // namespace Glaurung

#endif // !defined(POSITION_H_INCLUDED)
