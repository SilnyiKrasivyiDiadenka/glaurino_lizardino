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

#ifndef IUCI_HPP
#define IUCI_HPP

#include "../glaurino_lizardino/move/movefactory.h"
#include "../position.h"
#include <string>

namespace Glaurung {

class IUci
{
public:
    virtual ~IUci() = default;

    /// move_from_string() takes a position and a string as input, and attempts to
    /// convert the string to a move, using simple coordinate notation (g1f3,
    /// a7a8q, etc.).  In order to correctly parse en passant captures and castling
    /// moves, we need the position.  This function is not robust, and expects that
    /// the input move is legal and correctly formatted.

    std::unique_ptr<IMove> move_from_string(const Position &pos, const std::string &str)
    {
        const Color us{pos.side_to_move()};

        if (str.length() < 4) {
            return MoveFactory::CreateNone();
        }

        // Read the from and to squares:
        const Square from{square_from_string(str.substr(0, 2))};
        const Square to{square_from_string(str.substr(2, 4))};

        // Find the moving piece:
        const Piece piece{pos.piece_on(from)};

        // If the string has more than 4 characters, try to interpret the 5th
        // character as a promotion:
        if ((type_of_piece(piece) == PAWN) && (str.length() >= 5)) {
            switch (str[4]) {
            case 'n':
            case 'N':
                return MoveFactory::CreatePromotion(from, to, KNIGHT);
            case 'b':
            case 'B':
                return MoveFactory::CreatePromotion(from, to, BISHOP);
            case 'r':
            case 'R':
                return MoveFactory::CreatePromotion(from, to, ROOK);
            case 'q':
            case 'Q':
                return MoveFactory::CreatePromotion(from, to, QUEEN);
            }
        }

        if (piece == king_of_color(us)) {
            // Is this a castling move?  A king move is assumed to be a castling
            // move if the destination square is occupied by a friendly rook, or
            // if the distance between the source and destination squares is more
            // than 1.
            if (pos.piece_on(to) == rook_of_color(us))
                return MoveFactory::CreateCastle(from, to);
            else if (square_distance(from, to) > 1) {
                // This is a castling move, but we have to translate it to the
                // internal "king captures rook" representation.
                squareDeltaType delta = (to > from) ? SquareDelta::E : SquareDelta::W;
                Square s;
                for (s = from + delta;
                     pawn_rank(us, s) == RANK_1 && pos.piece_on(s) != rook_of_color(us);
                     s += delta)
                    ;
                if (pawn_rank(us, s) == RANK_1 && pos.piece_on(s) == rook_of_color(us))
                    return MoveFactory::CreateCastle(from, s);
            }
        } else if (piece == pawn_of_color(us)) {
            // En passant move?  We assume that a pawn move is an en passant move
            // without further testing if the destination square is epSquare.
            if (to == pos.ep_square())
                return MoveFactory::CreateEp(from, to);
        }

        return MoveFactory::Create(from, to);
    }

    /// move_to_string() converts a move to a string in coordinate notation
    /// (g1f3, a7a8q, etc.).  The only special case is castling moves, where we
    /// print in the e1g1 notation in normal chess mode, and in e1h1 notation in
    /// Chess960 mode.

    static std::string move_to_string(const IMove &m, const bool chess960)
    {
        std::string str;

        if (m.move_is_none()) {
            str = "(none)";
        } else if (m.move_is_null()) {
            str = "0000";
        } else {
            if (!chess960) {
                if ((m.move_from() == SQ_E1) && m.move_is_short_castle()) {
                    str = "e1g1";
                    return str;
                } else if ((m.move_from() == SQ_E1) && m.move_is_long_castle()) {
                    str = "e1c1";
                    return str;
                }
                if ((m.move_from() == SQ_E8) && m.move_is_short_castle()) {
                    str = "e8g8";
                    return str;
                } else if ((m.move_from() == SQ_E8) && m.move_is_long_castle()) {
                    str = "e8c8";
                    return str;
                }
            }
            str = square_to_string(m.move_from()) + square_to_string(m.move_to());
            if (m.move_promotion()) {
                str += piece_type_to_char(m.move_promotion(), false);
            }
        }
        return str;
    }
};

} // namespace Glaurung

#endif // IUCI_HPP
