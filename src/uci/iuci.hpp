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
#include "../glaurino_lizardino/position/positionfactory.h"
#include <iostream>
#include <string>

namespace Glaurung {

class IUci
{
public:
    virtual ~IUci() = default;

    /// FEN string for the initial position:
    static constexpr std::string_view StartPosition{
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"};

    /// move_from_string() takes a position and a string as input, and attempts to
    /// convert the string to a move, using simple coordinate notation (g1f3,
    /// a7a8q, etc.).  In order to correctly parse en passant captures and castling
    /// moves, we need the position.  This function is not robust, and expects that
    /// the input move is legal and correctly formatted.
    std::unique_ptr<IMove> move_from_string(const IPosition &pos, const std::string &str) const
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

        if (m.IsNone()) {
            str = "(none)";
        } else if (m.IsNull()) {
            str = "0000";
        } else {
            if (!chess960) {
                if ((m.SquareFrom() == SQ_E1) && m.IsShortCastle()) {
                    str = "e1g1";
                    return str;
                } else if ((m.SquareFrom() == SQ_E1) && m.IsLongCastle()) {
                    str = "e1c1";
                    return str;
                }
                if ((m.SquareFrom() == SQ_E8) && m.IsShortCastle()) {
                    str = "e8g8";
                    return str;
                } else if ((m.SquareFrom() == SQ_E8) && m.IsLongCastle()) {
                    str = "e8c8";
                    return str;
                }
            }
            str = square_to_string(m.SquareFrom()) + square_to_string(m.SquareTo());
            if (m.IsPromotion()) {
                str += piece_type_to_char(m.PromotionPieceType(), false);
            }
        }
        return str;
    }

    /// initializes the position object with the given FEN
    /// string. This function is not very robust - make sure that input FENs are
    /// correct (this is assumed to be the responsibility of the GUI).
    std::unique_ptr<IPosition> position_from_fen(const std::string &fen) const
    {
        int i;

        IPosition::rawData newPos{};

        // Board
        Rank rank{Rank::RANK_8};
        File file{File::FILE_A};
        for (i = 0; fen[i] != ' '; i++) {
            if (isdigit(fen[i])) {
                // Skip the given number of files
                if (IsFileWithDeltaValid(file, fen[i] - '1' + 1)) {
                    file = file + (fen[i] - '1' + 1);
                } else {
                    file = File::FILE_NONE;
                }
            } else {
                Square square = make_square(file, rank);
                switch (fen[i]) {
                case 'K':
                    newPos.piecesOnSquares[square] = WK;
                    if (IsFileWithDeltaValid(file, 1)) {
                        file = file + 1;
                    } else {
                        file = File::FILE_NONE;
                    }
                    break;
                case 'Q':
                    newPos.piecesOnSquares[square] = WQ;
                    if (IsFileWithDeltaValid(file, 1)) {
                        file = file + 1;
                    } else {
                        file = File::FILE_NONE;
                    }
                    break;
                case 'R':
                    newPos.piecesOnSquares[square] = WR;
                    if (IsFileWithDeltaValid(file, 1)) {
                        file = file + 1;
                    } else {
                        file = File::FILE_NONE;
                    }
                    break;
                case 'B':
                    newPos.piecesOnSquares[square] = WB;
                    if (IsFileWithDeltaValid(file, 1)) {
                        file = file + 1;
                    } else {
                        file = File::FILE_NONE;
                    }
                    break;
                case 'N':
                    newPos.piecesOnSquares[square] = WN;
                    if (IsFileWithDeltaValid(file, 1)) {
                        file = file + 1;
                    } else {
                        file = File::FILE_NONE;
                    }
                    break;
                case 'P':
                    newPos.piecesOnSquares[square] = WP;
                    if (IsFileWithDeltaValid(file, 1)) {
                        file = file + 1;
                    } else {
                        file = File::FILE_NONE;
                    }
                    break;
                case 'k':
                    newPos.piecesOnSquares[square] = BK;
                    if (IsFileWithDeltaValid(file, 1)) {
                        file = file + 1;
                    } else {
                        file = File::FILE_NONE;
                    }
                    break;
                case 'q':
                    newPos.piecesOnSquares[square] = BQ;
                    if (IsFileWithDeltaValid(file, 1)) {
                        file = file + 1;
                    } else {
                        file = File::FILE_NONE;
                    }
                    break;
                case 'r':
                    newPos.piecesOnSquares[square] = BR;
                    if (IsFileWithDeltaValid(file, 1)) {
                        file = file + 1;
                    } else {
                        file = File::FILE_NONE;
                    }
                    break;
                case 'b':
                    newPos.piecesOnSquares[square] = BB;
                    if (IsFileWithDeltaValid(file, 1)) {
                        file = file + 1;
                    } else {
                        file = File::FILE_NONE;
                    }
                    break;
                case 'n':
                    newPos.piecesOnSquares[square] = BN;
                    if (IsFileWithDeltaValid(file, 1)) {
                        file = file + 1;
                    } else {
                        file = File::FILE_NONE;
                    }
                    break;
                case 'p':
                    newPos.piecesOnSquares[square] = BP;
                    if (IsFileWithDeltaValid(file, 1)) {
                        file = file + 1;
                    } else {
                        file = File::FILE_NONE;
                    }
                    break;
                case '/':
                    file = FILE_A;
                    rank = rank - 1;
                    break;
                case ' ':
                    break;
                default:
                    std::cout << "Error in FEN at character " << i << std::endl;
                    return nullptr;
                }
            }
        }

        // Side to move
        i++;
        if (fen[i] == 'w') {
            newPos.sideToMove = Color::WHITE;
        } else if (fen[i] == 'b') {
            newPos.sideToMove = Color::BLACK;
        } else {
            std::cout << "Error in FEN at character " << i << std::endl;
            return nullptr;
        }

        // Castling rights:
        i++;
        if (fen[i] != ' ') {
            std::cout << "Error in FEN at character " << i << std::endl;
            return nullptr;
        }

        i++;
        const std::string searchChars{"KQkqabcdefghABCDEFGH-"};
        while ((i < fen.size()) && (searchChars.find(fen[i]) != std::string::npos)) {
            if (fen[i] == '-') {
                i++;
                break;
            } else if (fen[i] == 'K') {
                newPos.catleAllowedWhiteOO = true;
            } else if (fen[i] == 'Q') {
                newPos.catleAllowedWhiteOOO = true;
            } else if (fen[i] == 'k') {
                newPos.catleAllowedBlackOO = true;
            } else if (fen[i] == 'q') {
                newPos.catleAllowedBlackOOO = true;
            } else if (fen[i] >= 'A' && fen[i] <= 'H') {
                File kingFile{FILE_NONE};
                for (const auto square :
                     GetAllSquaresRange() | std::views::filter([](const auto &it) {
                         return (it >= SQ_B1) && (it <= SQ_G1);
                     })) {
                    if (newPos.piecesOnSquares[square] == WK) {
                        kingFile = square_file(square);
                    }
                }
                if (kingFile == FILE_NONE) {
                    std::cout << "Error in FEN at character " << i << std::endl;
                    return nullptr;
                }
                newPos.initialKFile = kingFile;
                File rookFile{File(fen[i] - 'A') + FILE_A};
                if (rookFile < newPos.initialKFile) {
                    newPos.catleAllowedWhiteOOO = true;
                    newPos.initialQRFile = rookFile;
                } else {
                    newPos.catleAllowedWhiteOO = true;
                    newPos.initialKRFile = rookFile;
                }
            } else if (fen[i] >= 'a' && fen[i] <= 'h') {
                File kingFile{FILE_NONE};
                for (const auto square :
                     GetAllSquaresRange() | std::views::filter([](const auto &it) {
                         return (it >= SQ_B8) && (it <= SQ_G8);
                     })) {
                    if (newPos.piecesOnSquares[square] == BK) {
                        kingFile = square_file(square);
                    }
                }
                if (kingFile == FILE_NONE) {
                    std::cout << "Error in FEN at character " << i << std::endl;
                    return nullptr;
                }
                newPos.initialKFile = kingFile;
                File rookFile{File(fen[i] - 'a') + FILE_A};
                if (rookFile < newPos.initialKFile) {
                    newPos.catleAllowedBlackOOO = true;
                    newPos.initialQRFile = rookFile;
                } else {
                    newPos.catleAllowedBlackOO = true;
                    newPos.initialKRFile = rookFile;
                }
            } else {
                std::cout << "Error in FEN at character " << i << std::endl;
                return nullptr;
            }
            i++;
        }

        while (fen[i] == ' ') {
            i++;
        }

        // En passant square
        if (i < static_cast<int>(fen.length()) - 2) {
            if ((fen[i] >= 'a') && (fen[i] <= 'h') && ((fen[i + 1] == '3') || (fen[i + 1] == '6'))) {
                newPos.epSquare = square_from_string(fen.substr(i, 2));
            }
        }

        return PositionFactory::Create(newPos);
    }

    /// converts the position object to a FEN string. This is
    /// probably only useful for debugging.
    std::string position_to_fen(const IPosition &pos) const
    {
        char pieceLetters[] = " PNBRQK  pnbrqk";
        std::string result;

        for (const auto rank : GetAllRanksRange() | std::views::reverse) {
            int skip{0};
            for (const auto file : GetAllFilesRange()) {
                Square square = make_square(file, rank);
                if (pos.square_is_occupied(square)) {
                    if (skip > 0) {
                        result += (char) skip + '0';
                    }
                    result += pieceLetters[pos.piece_on(square)];
                    skip = 0;
                } else {
                    skip++;
                }
            }
            if (skip > 0) {
                result += (char) skip + '0';
            }
            result += (rank > RANK_1) ? '/' : ' ';
        }

        result += (pos.side_to_move() == Color::WHITE) ? 'w' : 'b';
        result += ' ';
        if (pos.castle_rights() == IPosition::NO_CASTLES)
            result += '-';
        else {
            if (pos.can_castle_kingside(Color::WHITE))
                result += 'K';
            if (pos.can_castle_queenside(Color::WHITE))
                result += 'Q';
            if (pos.can_castle_kingside(Color::BLACK))
                result += 'k';
            if (pos.can_castle_queenside(Color::BLACK))
                result += 'q';
        }

        result += ' ';
        if (pos.ep_square() == SQ_NONE) {
            result += '-';
        } else {
            result += square_to_string(pos.ep_square());
        }

        return result;
    }

    /// prints an ASCII representation of the position to the standard output.
    void position_print(const IPosition &pos) const
    {
        char pieceStrings[][8] = {"| ? ",
                                  "| P ",
                                  "| N ",
                                  "| B ",
                                  "| R ",
                                  "| Q ",
                                  "| K ",
                                  "| ? ",
                                  "| ? ",
                                  "|=P=",
                                  "|=N=",
                                  "|=B=",
                                  "|=R=",
                                  "|=Q=",
                                  "|=K="};

        for (const auto rank : GetAllRanksRange() | std::views::reverse) {
            std::cout << "+---+---+---+---+---+---+---+---+\n";
            for (const auto file : GetAllFilesRange()) {
                Square sq = make_square(file, rank);
                Piece piece = pos.piece_on(sq);
                if (piece == EMPTY)
                    std::cout << ((square_color(sq) == Color::WHITE) ? "|   " : "| . ");
                else
                    std::cout << pieceStrings[piece];
            }
            std::cout << "|\n";
        }
        std::cout << "+---+---+---+---+---+---+---+---+\n";
        std::cout << position_to_fen(pos) << std::endl;
    }
};

} // namespace Glaurung

#endif // IUCI_HPP
