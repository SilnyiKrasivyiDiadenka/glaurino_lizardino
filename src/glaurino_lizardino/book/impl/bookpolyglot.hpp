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

#ifndef BOOKPOLYGLOT_HPP
#define BOOKPOLYGLOT_HPP

#include "../../move/movefactory.h"
#include "../../movegen/movegenfactory.h"
#include "../../positionhash/positionhashfactory.h"
#include "../ibook.h"
#include "polyglotbase.hpp"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <ranges>

namespace Glaurung {

class BookPolyGlot : public IBook, public PolyGlotBase
{
    friend class BookFactory;

public:
    virtual ~BookPolyGlot() = default;

    void Open(const std::string &fName) override
    {
        fileName_ = fName;

        bookFile_.open(fileName_, std::ios::binary);
        if (!bookFile_.is_open()) {
            std::cerr << "Failed to open book file " << fileName_ << std::endl;
            std::abort();
        }

        assert(sizeof(BookEntry) == 16);
        bookSize_ = std::filesystem::file_size(fileName_) / sizeof(BookEntry);
        if (bookSize_ == 0) {
            std::cerr << "Empty book file " << fileName_ << std::endl;
            std::abort();
        }
    }

    void Close() override
    {
        bookFile_.close();
        fileName_ = "";
    }

    bool IsOpen() const override { return bookFile_.is_open() && (bookSize_ > 0); }

    std::string FileName() const override { return IsOpen() ? fileName_ : ""; }

    std::unique_ptr<IMove> GetMove(const IPosition &pos) override
    {
        if (IsOpen()) {
            std::uintmax_t totalWeight{0};
            const auto positionHash{polyglotZobristPosHasher_->ComputeHash(pos)};

            std::vector<BookEntry> entries;
            for (const auto i : std::views::iota(find_key(positionHash), bookSize_)) {
                const auto entry{read_entry(i)};
                if (entry.key != positionHash) {
                    break;
                }
                entries.push_back(entry);
            }

            BookEntry bestEntry{SelectRandomByWeight(entries)};
            if (bestEntry.move != 0) {
                auto bestMove{BookEntryToMove(bestEntry)};
                if (!bestMove->IsNone()) {
                    for (const auto &move : moveGen_->generate_legal_moves(pos)) {
                        if (move == bestMove) {
                            return bestMove;
                        }
                    }
                }
            }
        }

        return MoveFactory::CreateNone();
    }

private:
    std::string fileName_{""};
    std::ifstream bookFile_;
    std::size_t bookSize_{0};
    std::unique_ptr<IPositionHash> polyglotZobristPosHasher_{
        PositionHashFactory::Create(PositionHashFactory::IMPL::POLYGLOT_ZOBRIST)};
    std::unique_ptr<IMoveGen> moveGen_{MoveGenFactory::Create()};

    BookPolyGlot() = default;

    // takes a book key as input, and does a binary search
    // through the book file for the given key.  The index to the first book
    // entry with the same key as the input is returned.  When the key is not
    // found in the book file, bookSize_ is returned.
    std::size_t find_key(const IPositionHash::Hash key)
    {
        BookEntry entry{};

        // Binary search (finds the leftmost entry)
        std::size_t left{0};
        std::size_t right{bookSize_ - 1};

        assert(left <= right);

        while (left < right) {
            const std::size_t mid{(left + right) / 2};
            assert(mid >= left && mid < right);

            entry = read_entry(mid);

            if (key <= entry.key) {
                right = mid;
            } else {
                left = mid + 1;
            }
        }

        assert(left == right);

        entry = read_entry(left);

        return (entry.key == key) ? left : bookSize_;
    }

    // takes an integer index as
    // input, and looks up the opening book entry at the given index in the book
    // file.  The book entry is copied to the return parameter.
    BookEntry read_entry(const std::size_t index)
    {
        assert((index >= 0) && (index < bookSize_));
        assert(bookFile_.is_open());

        const auto offset{static_cast<std::streamoff>(index) * sizeof(BookEntry)};
        bookFile_.seekg(offset);

        BookEntry result{};
        if (!bookFile_.read(reinterpret_cast<char *>(&result), sizeof(BookEntry))) {
            std::cerr << "Failed to read book entry at index " << index << std::endl;
            std::abort();
        }

        result = FixEndianess(result);

        return result;
    }
};

} // namespace Glaurung

#endif // BOOKPOLYGLOT_HPP
