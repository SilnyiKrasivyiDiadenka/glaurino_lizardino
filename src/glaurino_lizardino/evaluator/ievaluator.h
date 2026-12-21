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

#ifndef IEVALUATOR_H
#define IEVALUATOR_H

#include "../../glaurino_lizardino/position/iposition.h"
#include "../../value.h"

namespace Glaurung {

class IEvaluator
{
public:
    virtual ~IEvaluator() = default;

    virtual Value Evaluate(const IPosition &pos) = 0;

    virtual Value EvaluateFromColorPerspective(const IPosition &pos, const Color c)
    {
        return Evaluate(pos) * ((c == Color::WHITE) ? 1 : -1);
    }
};

} // namespace Glaurung

#endif // IEVALUATOR_H
