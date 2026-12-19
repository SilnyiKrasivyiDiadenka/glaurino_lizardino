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

#ifndef EVALUATORFACTORY_H
#define EVALUATORFACTORY_H

#include "ievaluator.h"
#include <memory>

namespace Glaurung {

class EvaluatorFactory
{
public:
    enum class IMPL {
        G22_QUICK_MIDDLEGAME_PST,
        G22_QUICK_ENDGAME_PST,
        G22_QUICK_NON_PAWN_MATERIAL
    };

    static std::unique_ptr<IEvaluator> Create(const std::uint8_t randomnessStrength,
                                              const IMPL impl);
};

} // namespace Glaurung

#endif // EVALUATORFACTORY_H
