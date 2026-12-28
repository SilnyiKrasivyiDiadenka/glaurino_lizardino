/*
    glaurino_lizardino, a UCI chess playing engine.
    Copyright (C) 2026 SilnyiKrasivyiDiadenka

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.

    https://github.com/SilnyiKrasivyiDiadenka/glaurino_lizardino
*/

/*
  The code in this file is based on the opening book code in PolyGlot
  by Fabien Letouzey.  PolyGlot is available under the GNU General
  Public License, and can be downloaded from http://wbec-ridderkerk.nl
*/

#ifndef BOOKPOLYGLOTINMEMORY_HPP
#define BOOKPOLYGLOTINMEMORY_HPP

#include "../../move/movefactory.h"
#include "../../movegen/movegenfactory.h"
#include "../../positionhash/positionhashfactory.h"
#include "../ibook.h"
#include "polyglotbase.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <unordered_map>
#include <vector>

namespace Glaurung {

class BookPolyGlotInMemory : public IBook, public PolyGlotBase
{
    friend class BookFactory;

public:
    virtual ~BookPolyGlotInMemory() = default;

    void Open(const std::string &fName) override
    {
        book_.clear();

        fileName_ = fName;

        std::ifstream bookFile(fileName_, std::ios::binary);
        if (!bookFile) {
            std::cerr << "Failed to open book file " << fileName_ << std::endl;
            std::abort();
        }

        assert(sizeof(BookEntry) == 16);
        if (std::filesystem::file_size(fileName_) / sizeof(BookEntry) == 0) {
            std::cerr << "Empty book file " << fileName_ << std::endl;
            std::abort();
        }

        BookEntry newEntry{};
        while (bookFile.read(reinterpret_cast<char *>(&newEntry), sizeof(BookEntry))) {
            newEntry = FixEndianess(newEntry);
            book_[newEntry.key].push_back(newEntry);
        }

        bookFile.close();
    }

    void Close() override
    {
        book_.clear();
        fileName_ = "";
    }

    bool IsOpen() const override { return book_.size() > 0; }

    std::string FileName() const override { return IsOpen() ? fileName_ : ""; }

    std::unique_ptr<IMove> GetMove(const IPosition &pos) override
    {
        if (IsOpen()) {
            const auto positionHash{polyglotZobristPosHasher_->ComputeHash(pos)};
            if (book_.contains(positionHash)) {
                auto bestEntry = SelectRandomByWeight(book_.at(positionHash));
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
        }
        return MoveFactory::CreateNone();
    }

private:
    std::string fileName_{""};
    std::unordered_map<IPositionHash::Hash, std::vector<BookEntry>> book_{};
    std::unique_ptr<IPositionHash> polyglotZobristPosHasher_{
        PositionHashFactory::Create(PositionHashFactory::IMPL::POLYGLOT_ZOBRIST)};
    std::unique_ptr<IMoveGen> moveGen_{MoveGenFactory::Create()};

    BookPolyGlotInMemory() = default;
};

} // namespace Glaurung

#endif // BOOKPOLYGLOTINMEMORY_HPP
