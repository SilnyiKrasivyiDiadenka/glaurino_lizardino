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

#ifndef IMATERIALINFO_H
#define IMATERIALINFO_H

#include "../../endgame.h"
#include "../../glaurino_lizardino/position/iposition.h"
#include "../../scale.h"
#include "../../value.h"

namespace Glaurung {

/// MaterialInfo is a class which contains various information about a
/// material configuration.  It contains a material balance evaluation,
/// a function pointer to a special endgame evaluation function (which in
/// most cases is NULL, meaning that the standard evaluation function will
/// be used), and "scale factors" for black and white.
///
/// The scale factors are used to scale the evaluation score up or down.
/// For instance, in KRB vs KR endgames, the score is scaled down by a factor
/// of 4, which will result in scores of absolute value less than one pawn.

class IMaterialInfo
{
public:
    struct info
    {
        Value mgValue_{0};
        Value egValue_{0};
        std::int32_t spaceWeight_{0};
        std::array<ScaleFactor, 2> factor_ = {SCALE_FACTOR_NORMAL, SCALE_FACTOR_NORMAL};
        EndgameEvaluationFunction *evaluationFunction_{nullptr};
        std::array<ScalingFunction *, 2> scalingFunction_{nullptr};
    };

    virtual ~IMaterialInfo() = default;

    /// MaterialInfo::mg_value and MaterialInfo::eg_value simply returns the
    /// material balance evaluation for the middle game and the endgame.
    virtual Value mg_value() const = 0;
    virtual Value eg_value() const = 0;

    /// MaterialInfo::scale_factor takes a position and a color as input, and
    /// returns a scale factor for the given color.  We have to provide the
    /// position in addition to the color, because the scale factor need not
    /// be a constant:  It can also be a function which should be applied to
    /// the position.  For instance, in KBP vs K endgames, a scaling function
    /// which checks for draws with rook pawns and wrong-colored bishops.
    virtual ScaleFactor scale_factor(const IPosition &pos, const Color c) const = 0;

    /// MaterialInfo::space_weight() simply returns the weight for the space
    /// evaluation for this material configuration.
    virtual std::int32_t space_weight() const = 0;

    /// MaterialInfo::specialized_eval_exists decides whether there is a
    /// specialized evaluation function for the current material configuration,
    /// or if the normal evaluation function should be used.
    virtual bool specialized_eval_exists() const = 0;

    /// MaterialInfo::evaluate applies a specialized evaluation function to a
    /// given position object.  It should only be called when
    /// this->specialized_eval_exists() returns 'true'.
    virtual Value evaluate(const IPosition &pos) const = 0;
};

} // namespace Glaurung

#endif // IMATERIALINFO_H
