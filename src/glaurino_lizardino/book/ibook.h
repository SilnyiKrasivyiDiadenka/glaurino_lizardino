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

#ifndef IBOOK_H
#define IBOOK_H

#include "../move/imove.h"
#include "../position/iposition.h"
#include <memory>
#include <string>

namespace Glaurung {

class IBook
{
public:
    virtual ~IBook() = default;

    // opens a book file with a given file name.
    virtual void Open(const std::string &fName) = 0;

    // closes the currently open book file.
    virtual void Close() = 0;

    // tests whether a book file has been opened.
    virtual bool IsOpen() const = 0;

    // returns the file name of the currently active book,
    // or the empty string if no book is open.
    virtual std::string FileName() const = 0;

    // gets a book move for a given position.  Returns
    // MOVE_NONE if no book move is found.
    virtual std::unique_ptr<IMove> GetMove(const IPosition &pos) = 0;
};

} // namespace Glaurung

#endif // IBOOK_H
