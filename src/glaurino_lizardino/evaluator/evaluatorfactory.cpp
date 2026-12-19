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

#include "evaluatorfactory.h"
#include "impl/evaluatorquickendgamepst.hpp"
#include "impl/evaluatorquickmiddlegamepst.hpp"
#include "impl/evaluatorquicknonpawnmaterial.h"

namespace Glaurung {

std::unique_ptr<IEvaluator> EvaluatorFactory::Create(const std::uint8_t randomnessStrength,
                                                     const IMPL impl)
{
    switch (impl) {
    case IMPL::G22_QUICK_MIDDLEGAME_PST:
        return std::unique_ptr<IEvaluator>(new EvaluatorQuickMiddlegamePst(randomnessStrength));
    case IMPL::G22_QUICK_ENDGAME_PST:
        return std::unique_ptr<IEvaluator>(new EvaluatorQuickEndgamePst(randomnessStrength));
    case IMPL::G22_QUICK_NON_PAWN_MATERIAL:
        return std::unique_ptr<IEvaluator>(new EvaluatorQuickNonPawnMaterial());
    }
    return nullptr;
}

} // namespace Glaurung
