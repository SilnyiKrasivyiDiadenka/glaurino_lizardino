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

#ifndef POSITION_H
#define POSITION_H

#include "../../../bitboard.h"
#include "../../../color.h"
#include "../../../direction.h"
#include "../../../piece.h"
#include "../../../square.h"
#include "../../../value.h"
#include "../../move/imove.h"
#include "../../positionhistory/positionhistoryfactory.h"
#include "../iposition.h"
#include <array>
#include <memory>

namespace Glaurung {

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

class Position final : public IPosition
{
    friend class PositionFactory;

public:
    virtual ~Position() = default;

    // Copying
    std::unique_ptr<IPosition> clone() const override;
    std::unique_ptr<IPosition> clone_flipped() const override;

    // The piece on a given square
    Piece piece_on(const Square s) const override;
    PieceType type_of_piece_on(const Square s) const override;
    Color color_of_piece_on(const Square s) const override;
    bool square_is_empty(const Square s) const override;
    bool square_is_occupied(const Square s) const override;
    Value midgame_value_of_piece_on(const Square s) const override;
    Value endgame_value_of_piece_on(const Square s) const override;

    // Side to move
    Color side_to_move() const override;

    // Bitboard representation of the position
    Bitboard empty_squares() const override;
    Bitboard occupied_squares() const override;
    Bitboard pieces_of_color(const Color c) const override;
    Bitboard pieces_of_type(const PieceType pt) const override;
    Bitboard pieces_of_color_and_type(const Color c, const PieceType pt) const override;
    Bitboard pawns() const override;
    Bitboard knights() const override;
    Bitboard bishops() const override;
    Bitboard rooks() const override;
    Bitboard queens() const override;
    Bitboard kings() const override;
    Bitboard rooks_and_queens() const override;
    Bitboard bishops_and_queens() const override;
    Bitboard sliders() const override;
    Bitboard pawns(const Color c) const override;
    Bitboard knights(const Color c) const override;
    Bitboard bishops(const Color c) const override;
    Bitboard rooks(const Color c) const override;
    Bitboard queens(const Color c) const override;
    Bitboard kings(const Color c) const override;
    Bitboard rooks_and_queens(const Color c) const override;
    Bitboard bishops_and_queens(const Color c) const override;
    Bitboard sliders_of_color(const Color c) const override;

    // Number of pieces of each color and type
    std::uint8_t piece_count(const Color c, const PieceType pt) const override;
    std::uint8_t pawn_count(const Color c) const override;
    std::uint8_t knight_count(const Color c) const override;
    std::uint8_t bishop_count(const Color c) const override;
    std::uint8_t rook_count(const Color c) const override;
    std::uint8_t queen_count(const Color c) const override;

    // The en passant square:
    Square ep_square() const override;

    // Current king position for each color
    Square king_square(const Color c) const override;

    // Castling rights.
    CastleRights castle_rights() const override;
    bool can_castle_kingside(const Color c) const override;
    bool can_castle_queenside(const Color c) const override;
    bool can_castle(const Color c) const override;
    Square initial_kr_square(const Color c) const override;
    Square initial_qr_square(const Color c) const override;

    // Attack bitboards
    Bitboard pawn_attacks(const Color c, const Square s) const override;
    Bitboard white_pawn_attacks(const Square s) const override;
    Bitboard black_pawn_attacks(const Square s) const override;
    Bitboard knight_attacks(const Square s) const override;
    Bitboard bishop_attacks(const Square s) const override;
    Bitboard rook_attacks(const Square s) const override;
    Bitboard queen_attacks(const Square s) const override;
    Bitboard king_attacks(const Square s) const override;

    // Bitboards for pinned pieces and discovered check candidates
    Bitboard discovered_check_candidates(const Color c) const override;
    Bitboard pinned_pieces(const Color c) const override;

    // Checking pieces
    Bitboard checkers() const override;

    // Piece lists:
    Square piece_list(const Color c, const PieceType pt, const std::uint8_t index) const override;
    Square pawn_list(const Color c, const std::uint8_t index) const override;
    Square knight_list(const Color c, const std::uint8_t index) const override;
    Square bishop_list(const Color c, const std::uint8_t index) const override;
    Square rook_list(const Color c, const std::uint8_t index) const override;
    Square queen_list(const Color c, const std::uint8_t index) const override;

    // Attack information for a given square
    bool square_is_attacked(const Square s, const Color c) const override;
    Bitboard attacks_to(const Square s) const override;
    Bitboard attacks_to(const Square s, const Color c) const override;
    bool is_check() const override;
    bool piece_attacks_square(const Square f, const Square t) const override;
    bool white_pawn_attacks_square(const Square f, const Square t) const override;
    bool black_pawn_attacks_square(const Square f, const Square t) const override;
    bool knight_attacks_square(const Square f, const Square t) const override;
    bool bishop_attacks_square(const Square f, const Square t) const override;
    bool rook_attacks_square(const Square f, const Square t) const override;
    bool queen_attacks_square(const Square f, const Square t) const override;
    bool king_attacks_square(const Square f, const Square t) const override;

    // Properties of moves
    bool move_is_legal(const IMove &m) const override;
    bool move_is_legal(const IMove &m, const Bitboard pinned) const override;
    bool move_is_check(const IMove &m) const override;
    bool move_is_check(const IMove &m, const Bitboard dcCandidates) const override;
    bool move_is_capture(const IMove &m) const override;
    bool move_is_pawn_push_to_7th(const IMove &m) const override;
    bool move_is_passed_pawn_push(const IMove &m) const override;
    bool move_was_passed_pawn_push(const IMove &m) const override;
    bool move_attacks_square(const IMove &m, const Square s) const override;

    // Information about pawns
    bool pawn_is_passed(const Color c, const Square s) const override;
    bool pawn_is_isolated(const Color c, const Square s) const override;
    bool pawn_is_doubled(const Color c, const Square s) const override;

    // Open and half-open files
    bool file_is_open(const File f) const override;
    bool file_is_half_open(const Color c, const File f) const override;

    // Weak squares
    bool square_is_weak(const Square s, const Color c) const override;

    // Doing moves
    void do_move(const IMove &m) override;
    void do_move(const IMove &m, const Bitboard dcCandidates) override;
    void do_null_move() override;

    // Static exchange evaluation
    Value see(const Square from, const Square to) const override;
    Value see(const IMove &m) const override;

    // Game termination checks
    bool is_mate() override;
    bool is_draw() const override;

    // Check if one side threatens a mate in one
    bool has_mate_threat(const Color c) const override;

    // Number of plies since the last non-reversible move
    std::uint8_t rule_50_counter() const override;

    // Other properties of the position
    bool opposite_colored_bishops() const override;
    bool has_pawn_on_7th(const Color c) const override;

    // Reset the gamePly variable to 0
    void reset_game_ply() override;

    // Position consistency check, for debugging
    bool is_ok() const override;

private:
    Position() = delete;
    Position(const rawData &newPos);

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

    // Bitboards
    std::array<Bitboard, 2> byColorBB{};
    std::array<Bitboard, 8> byTypeBB{};
    Bitboard checkersBB{};

    // Board
    std::array<Piece, 64> board{};

    // Piece counts
    std::array<std::array<std::uint8_t, 8>, 2> pieceCount{}; // [color][pieceType]

    // Piece lists
    std::array<std::array<std::array<Square, 16>, 8>, 2> pieceList{}; // [color][pieceType][index]
    std::array<std::uint8_t, 64> index{};

    // Other info
    Color sideToMove{};
    CastleRights castleRights{};
    File initialKFile{};
    File initialKRFile{};
    File initialQRFile{};
    Square epSquare{};
    std::array<Square, 2> kingSquare{};
    MoveHolder lastMove;
    positionHistoryHolder history{PositionHistoryFactory::Create()};
    std::uint8_t rule50{};
    std::uint16_t gamePly{};

    std::array<CastleRights, 64> castleRightsMask{[]() {
        std::array<CastleRights, 64> result;
        result.fill(CastleRights::ALL_CASTLES);
        return result;
    }()};
};

} // namespace Glaurung

#endif // POSITION_H
