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

#ifndef IPOSITION_H
#define IPOSITION_H

#include "../../bitboard.h"
#include "../../piece.h"
#include "../../value.h"
#include "../move/imove.h"
#include <memory>

namespace Glaurung {

class IPosition
{
public:
    enum CastleRights : std::uint8_t {
        NO_CASTLES = 0b000,
        WHITE_OO = 0b0001,
        BLACK_OO = 0b0010,
        WHITE_OOO = 0b0100,
        BLACK_OOO = 0b1000,
        ALL_CASTLES = 0b1111
    };

    struct rawData
    {
        std::array<Piece, 64> piecesOnSquares{[]() {
            std::array<Piece, 64> result;
            result.fill(Piece::EMPTY);
            return result;
        }()};
        bool catleAllowedWhiteOO{false};
        bool catleAllowedWhiteOOO{false};
        bool catleAllowedBlackOO{false};
        bool catleAllowedBlackOOO{false};
        Square epSquare{Square::SQ_NONE};
        Color sideToMove{Color::WHITE};
        File initialKFile{FILE_NONE};
        File initialQRFile{FILE_NONE};
        File initialKRFile{FILE_NONE};
    };

    virtual ~IPosition() = default;

    // Copying
    virtual std::unique_ptr<IPosition> clone() const = 0;
    virtual std::unique_ptr<IPosition> clone_flipped() const = 0;

    // The piece on a given square
    virtual Piece piece_on(const Square s) const = 0;
    virtual PieceType type_of_piece_on(const Square s) const = 0;
    virtual Color color_of_piece_on(const Square s) const = 0;
    virtual bool square_is_empty(const Square s) const = 0;
    virtual bool square_is_occupied(const Square s) const = 0;
    virtual Value midgame_value_of_piece_on(const Square s) const = 0;
    virtual Value endgame_value_of_piece_on(const Square s) const = 0;

    // Side to move
    virtual Color side_to_move() const = 0;

    // Bitboard representation of the position
    virtual Bitboard empty_squares() const = 0;
    virtual Bitboard occupied_squares() const = 0;
    virtual Bitboard pieces_of_color(const Color c) const = 0;
    virtual Bitboard pieces_of_type(const PieceType pt) const = 0;
    virtual Bitboard pieces_of_color_and_type(const Color c, const PieceType pt) const = 0;
    virtual Bitboard pawns() const = 0;
    virtual Bitboard knights() const = 0;
    virtual Bitboard bishops() const = 0;
    virtual Bitboard rooks() const = 0;
    virtual Bitboard queens() const = 0;
    virtual Bitboard kings() const = 0;
    virtual Bitboard rooks_and_queens() const = 0;
    virtual Bitboard bishops_and_queens() const = 0;
    virtual Bitboard sliders() const = 0;
    virtual Bitboard pawns(const Color c) const = 0;
    virtual Bitboard knights(const Color c) const = 0;
    virtual Bitboard bishops(const Color c) const = 0;
    virtual Bitboard rooks(const Color c) const = 0;
    virtual Bitboard queens(const Color c) const = 0;
    virtual Bitboard kings(const Color c) const = 0;
    virtual Bitboard rooks_and_queens(const Color c) const = 0;
    virtual Bitboard bishops_and_queens(const Color c) const = 0;
    virtual Bitboard sliders_of_color(const Color c) const = 0;

    // Number of pieces of each color and type
    virtual std::uint8_t piece_count(const Color c, const PieceType pt) const = 0;
    virtual std::uint8_t pawn_count(const Color c) const = 0;
    virtual std::uint8_t knight_count(const Color c) const = 0;
    virtual std::uint8_t bishop_count(const Color c) const = 0;
    virtual std::uint8_t rook_count(const Color c) const = 0;
    virtual std::uint8_t queen_count(const Color c) const = 0;

    // The en passant square:
    virtual Square ep_square() const = 0;

    // Current king position for each color
    virtual Square king_square(const Color c) const = 0;

    // Castling rights.
    virtual CastleRights castle_rights() const = 0;
    virtual bool can_castle_kingside(const Color c) const = 0;
    virtual bool can_castle_queenside(const Color c) const = 0;
    virtual bool can_castle(const Color c) const = 0;
    virtual Square initial_kr_square(const Color c) const = 0;
    virtual Square initial_qr_square(const Color c) const = 0;

    // Attack bitboards
    virtual Bitboard pawn_attacks(const Color c, const Square s) const = 0;
    virtual Bitboard white_pawn_attacks(const Square s) const = 0;
    virtual Bitboard black_pawn_attacks(const Square s) const = 0;
    virtual Bitboard knight_attacks(const Square s) const = 0;
    virtual Bitboard bishop_attacks(const Square s) const = 0;
    virtual Bitboard rook_attacks(const Square s) const = 0;
    virtual Bitboard queen_attacks(const Square s) const = 0;
    virtual Bitboard king_attacks(const Square s) const = 0;

    // Bitboards for pinned pieces and discovered check candidates
    virtual Bitboard discovered_check_candidates(const Color c) const = 0;
    virtual Bitboard pinned_pieces(const Color c) const = 0;

    // Checking pieces
    virtual Bitboard checkers() const = 0;

    // Piece lists:
    virtual Square piece_list(const Color c, const PieceType pt, const std::uint8_t index) const = 0;
    virtual Square pawn_list(const Color c, const std::uint8_t index) const = 0;
    virtual Square knight_list(const Color c, const std::uint8_t index) const = 0;
    virtual Square bishop_list(const Color c, const std::uint8_t index) const = 0;
    virtual Square rook_list(const Color c, const std::uint8_t index) const = 0;
    virtual Square queen_list(const Color c, const std::uint8_t index) const = 0;

    // Attack information for a given square
    virtual bool square_is_attacked(const Square s, const Color c) const = 0;
    virtual Bitboard attacks_to(const Square s) const = 0;
    virtual Bitboard attacks_to(const Square s, const Color c) const = 0;
    virtual bool is_check() const = 0;
    virtual bool piece_attacks_square(const Square f, const Square t) const = 0;
    virtual bool white_pawn_attacks_square(const Square f, const Square t) const = 0;
    virtual bool black_pawn_attacks_square(const Square f, const Square t) const = 0;
    virtual bool knight_attacks_square(const Square f, const Square t) const = 0;
    virtual bool bishop_attacks_square(const Square f, const Square t) const = 0;
    virtual bool rook_attacks_square(const Square f, const Square t) const = 0;
    virtual bool queen_attacks_square(const Square f, const Square t) const = 0;
    virtual bool king_attacks_square(const Square f, const Square t) const = 0;

    // Properties of moves
    virtual bool move_is_legal(const IMove &m) const = 0;
    virtual bool move_is_legal(const IMove &m, const Bitboard pinned) const = 0;
    virtual bool move_is_check(const IMove &m) const = 0;
    virtual bool move_is_check(const IMove &m, const Bitboard dcCandidates) const = 0;
    virtual bool move_is_capture(const IMove &m) const = 0;
    virtual bool move_is_pawn_push_to_7th(const IMove &m) const = 0;
    virtual bool move_is_passed_pawn_push(const IMove &m) const = 0;
    virtual bool move_was_passed_pawn_push(const IMove &m) const = 0;
    virtual bool move_attacks_square(const IMove &m, const Square s) const = 0;

    // Information about pawns
    virtual bool pawn_is_passed(const Color c, const Square s) const = 0;
    virtual bool pawn_is_isolated(const Color c, const Square s) const = 0;
    virtual bool pawn_is_doubled(const Color c, const Square s) const = 0;

    // Open and half-open files
    virtual bool file_is_open(const File f) const = 0;
    virtual bool file_is_half_open(const Color c, const File f) const = 0;

    // Weak squares
    virtual bool square_is_weak(const Square s, const Color c) const = 0;

    // Doing moves
    virtual void do_move(const IMove &m) = 0;
    virtual void do_move(const IMove &m, const Bitboard dcCandidates) = 0;
    virtual void do_null_move() = 0;

    // Static exchange evaluation
    virtual Value see(const Square from, const Square to) const = 0;
    virtual Value see(const IMove &m) const = 0;

    // Game termination checks
    virtual bool is_mate() = 0;
    virtual bool is_draw() const = 0;

    // Check if one side threatens a mate in one
    virtual bool has_mate_threat(const Color c) const = 0;

    // Number of plies since the last non-reversible move
    virtual std::uint8_t rule_50_counter() const = 0;

    // Other properties of the position
    virtual bool opposite_colored_bishops() const = 0;
    virtual bool has_pawn_on_7th(const Color c) const = 0;

    // Reset the gamePly variable to 0
    virtual void reset_game_ply() = 0;

    // IPosition consistency check, for debugging
    virtual bool is_ok() const = 0;
};

inline IPosition::CastleRights operator^(const IPosition::CastleRights &lhs,
                                         const IPosition::CastleRights &rhs)
{
    using Underlying = std::underlying_type_t<IPosition::CastleRights>;
    return static_cast<IPosition::CastleRights>(static_cast<Underlying>(lhs)
                                                ^ static_cast<Underlying>(rhs));
}

inline IPosition::CastleRights operator|(const IPosition::CastleRights &lhs,
                                         const IPosition::CastleRights &rhs)
{
    using Underlying = std::underlying_type_t<IPosition::CastleRights>;
    return static_cast<IPosition::CastleRights>(static_cast<Underlying>(lhs)
                                                | static_cast<Underlying>(rhs));
}

inline IPosition::CastleRights &operator^=(IPosition::CastleRights &lhs,
                                           const IPosition::CastleRights &rhs)
{
    using Underlying = std::underlying_type_t<IPosition::CastleRights>;
    lhs = static_cast<IPosition::CastleRights>(static_cast<Underlying>(lhs)
                                               ^ static_cast<Underlying>(rhs));
    return lhs;
}

inline IPosition::CastleRights &operator&=(IPosition::CastleRights &lhs,
                                           const IPosition::CastleRights &rhs)
{
    using Underlying = std::underlying_type_t<IPosition::CastleRights>;
    lhs = static_cast<IPosition::CastleRights>(static_cast<Underlying>(lhs)
                                               & static_cast<Underlying>(rhs));
    return lhs;
}

inline IPosition::CastleRights &operator|=(IPosition::CastleRights &lhs,
                                           const IPosition::CastleRights &rhs)
{
    using Underlying = std::underlying_type_t<IPosition::CastleRights>;
    lhs = static_cast<IPosition::CastleRights>(static_cast<Underlying>(lhs)
                                               | static_cast<Underlying>(rhs));
    return lhs;
}

} // namespace Glaurung

#endif // IPOSITION_H
