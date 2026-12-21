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

#ifndef GAMEPHASE_HPP
#define GAMEPHASE_HPP

#include "../../evaluator/evaluatorfactory.h"
#include "../igamephase.h"

namespace Glaurung {

class GamePhase final : public IGamePhase
{
    friend class GamePhaseFactory;

public:
    virtual ~GamePhase() = default;

    phase GetGamePhase(const IPosition &pos) override
    {
        // The purpose of the Value(325) terms below is to make sure the difference
        // between MidgameLimit and EndgameLimit is a power of 2, which should make
        // the division at the end of the function a bit faster.

        constexpr Value MidgameLimit{2 * QueenValueMidgame + 2 * RookValueMidgame
                                     + 6 * BishopValueMidgame + Value(325)};
        constexpr Value EndgameLimit{4 * RookValueMidgame - Value(325)};

        Value npm = evalQuickNonPawnMaterial_->EvaluateFromColorPerspective(pos, Color::WHITE)
                    + evalQuickNonPawnMaterial_->EvaluateFromColorPerspective(pos, Color::BLACK);

        if (npm >= MidgameLimit) {
            return PHASE_MIDGAME;
        } else if (npm <= EndgameLimit) {
            return PHASE_ENDGAME;
        } else {
            const auto ph{((npm - EndgameLimit) * 128) / (MidgameLimit - EndgameLimit)};
            assert(ph >= 0);
            assert(ph <= 255);
            return static_cast<phase>(ph);
        }
    }

private:
    GamePhase() = default;

    std::unique_ptr<IEvaluator> evalQuickNonPawnMaterial_{
        EvaluatorFactory::Create(0, EvaluatorFactory::IMPL::G22_QUICK_NON_PAWN_MATERIAL)};

public:
};

} // namespace Glaurung

#endif // GAMEPHASE_HPP
