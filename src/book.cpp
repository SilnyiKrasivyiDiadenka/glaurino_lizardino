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

/*
  The code in this file is based on the opening book code in PolyGlot
  by Fabien Letouzey.  PolyGlot is available under the GNU General
  Public License, and can be downloaded from http://wbec-ridderkerk.nl
*/

////
//// Includes
////

#include "book.h"
#include "glaurino_lizardino/genrand/genrandfactory.h"
#include "glaurino_lizardino/move/movefactory.h"
#include "glaurino_lizardino/positionhash/positionhashfactory.h"
#include "movegen.h"
#include <cassert>
#include <iostream>

namespace Glaurung {

////
//// Global variables
////

Book OpeningBook;

////
//// Local definitions
////

namespace {

auto randGen = GenRandFactory::Create();
auto polyglotZobristPosHasher = PositionHashFactory::Create(
    PositionHashFactory::IMPL::POLYGLOT_ZOBRIST);

std::uint64_t read_integer(FILE *file, std::uint8_t size)
{
    assert(file != NULL);
    assert(size > 0 && size <= 8);

    std::uint64_t result{0};
    for ([[maybe_unused]] const auto _ : std::views::iota(0u, size)) {
        const int b{fgetc(file)};
        if (b == EOF) {
            std::cerr << "Failed to read " << size << " bytes from book file" << std::endl;
            exit(EXIT_FAILURE);
        }
        assert(b >= 0 && b < 256);
        result = (result << 8) | b;
    }
    return result;
}

} // namespace

////
//// Functions
////

/// Constructor

Book::Book()
{
    bookFile = NULL;
    bookSize = 0;
}

/// Book::open() opens a book file with a given file name.

void Book::open(const std::string &fName)
{
    fileName = fName;
    bookFile = fopen(fileName.c_str(), "rb");
    if (bookFile != NULL) {
        if (fseek(bookFile, 0, SEEK_END) == -1) {
            std::cerr << "Failed to open book file " << fileName << std::endl;
            exit(EXIT_FAILURE);
        }
        bookSize = ftell(bookFile) / 16;
        if (bookSize == -1) {
            std::cerr << "Failed to open book file " << fileName << std::endl;
            exit(EXIT_FAILURE);
        }
    }
}

/// Book::close() closes the currently open book file.

void Book::close()
{
    if (bookFile != NULL && fclose(bookFile) == EOF) {
        std::cerr << "Failed to close book file" << std::endl;
        exit(EXIT_FAILURE);
    }
}

/// Book::is_open() tests whether a book file has been opened.

bool Book::is_open() const
{
    return bookFile != NULL && bookSize != 0;
}

/// Book::file_name() returns the file name of the currently active book,
/// or the empty string if no book is open.

const std::string Book::file_name() const
{
    return is_open() ? fileName : "";
}

/// Book::get_move() gets a book move for a given position.  Returns
/// MOVE_NONE if no book move is found.

std::unique_ptr<IMove> Book::get_move(const Position &pos) const
{
    if (is_open()) {
        auto bestMove = MoveFactory::CreateNone();
        int bestScore{0};
        int score{0};
        const auto key{polyglotZobristPosHasher->ComputeHash(pos)};

        for (int i = find_key(key); i < bookSize; i++) {
            BookEntry entry{};
            read_entry(entry, i);
            if (entry.key != key) {
                break;
            }
            score = entry.count;
            assert(score > 0);

            bestScore += score;
            if (int(randGen->genrand_uint32() % bestScore) < score) {
                bestMove = MoveFromEntry(entry);
            }
        }

        if (bestMove != 0) {
            for (const auto &move : generate_legal_moves(pos)) {
                if (move == bestMove) {
                    return move->Clone();
                }
            }
        }
    }
    return MoveFactory::CreateNone();
}

std::unique_ptr<IMove> Book::MoveFromEntry(const BookEntry &entry) const
{
    auto squareTo = static_cast<Square>(entry.move & 0b0000'0000'0011'1111);
    auto squareFrom = static_cast<Square>((entry.move & 0b0000'1111'1100'0000) >> 6);
    PieceType promotionPieceType{[&entry]() {
        auto promotionRaw = static_cast<std::uint8_t>((entry.move & 0b0111'0000'0000'0000) >> 12);
        switch (promotionRaw) {
        case 0:
            return NO_PIECE_TYPE;
        case 1:
            return KNIGHT;
        case 2:
            return BISHOP;
        case 3:
            return ROOK;
        case 4:
            return QUEEN;
        default:
            std::cerr << "Book::MoveFromEntry() invalid promotion piece type '" << promotionRaw
                      << "'" << std::endl;
            std::abort();
        }
    }()};

    if (promotionPieceType == NO_PIECE_TYPE) {
        return MoveFactory::Create(squareFrom, squareTo);
    } else {
        return MoveFactory::CreatePromotion(squareFrom, squareTo, promotionPieceType);
    }
}

/// Book::find_key() takes a book key as input, and does a binary search
/// through the book file for the given key.  The index to the first book
/// entry with the same key as the input is returned.  When the key is not
/// found in the book file, bookSize is returned.

int Book::find_key(uint64_t key) const
{
    int left, right, mid;
    BookEntry entry;

    // Binary search (finds the leftmost entry)
    left = 0;
    right = bookSize - 1;

    assert(left <= right);

    while (left < right) {
        mid = (left + right) / 2;
        assert(mid >= left && mid < right);

        read_entry(entry, mid);

        if (key <= entry.key) {
            right = mid;
        } else {
            left = mid + 1;
        }
    }

    assert(left == right);

    read_entry(entry, left);

    return (entry.key == key) ? left : bookSize;
}

/// Book::read_entry() takes a BookEntry reference and an integer index as
/// input, and looks up the opening book entry at the given index in the book
/// file.  The book entry is copied to the first input parameter.

void Book::read_entry(BookEntry &entry, int n) const
{
    assert(n >= 0 && n < bookSize);
    assert(bookFile != NULL);

    if (fseek(bookFile, n * 16, SEEK_SET) == -1) {
        std::cerr << "Failed to read book entry at index " << n << std::endl;
        exit(EXIT_FAILURE);
    }

    entry.key = read_integer(bookFile, 8);
    entry.move = read_integer(bookFile, 2);
    entry.count = read_integer(bookFile, 2);
    entry.n = read_integer(bookFile, 2);
    entry.sum = read_integer(bookFile, 2);
}

} // namespace Glaurung