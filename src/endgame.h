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

#if !defined(ENDGAME_H_INCLUDED)
#define ENDGAME_H_INCLUDED

////
//// Includes
////

#include "glaurino_lizardino/evaluator/evaluatorfactory.h"
#include "glaurino_lizardino/position/iposition.h"
#include "scale.h"
#include "value.h"

namespace Glaurung {

////
//// Types
////

/// Abstract base class for all special endgame evaluation functions:

class EndgameEvaluationFunction
{
public:
    EndgameEvaluationFunction(Color c);
    virtual ~EndgameEvaluationFunction() {}

    virtual Value apply(const IPosition &pos) = 0;

protected:
    Color strongerSide, weakerSide;

    std::unique_ptr<IEvaluator> evaluatorNonPawnMaterial_{
        EvaluatorFactory::Create(0, EvaluatorFactory::IMPL::G22_QUICK_NON_PAWN_MATERIAL)};
};

/// Subclasses for various concrete endgames:

// Generic "mate lone king" eval:
class KXKEvaluationFunction : public EndgameEvaluationFunction
{
public:
    KXKEvaluationFunction(Color c);
    Value apply(const IPosition &pos);
};

// KBN vs K:
class KBNKEvaluationFunction : public EndgameEvaluationFunction
{
public:
    KBNKEvaluationFunction(Color c);
    Value apply(const IPosition &pos);
};

// KP vs K:
class KPKEvaluationFunction : public EndgameEvaluationFunction
{
public:
    KPKEvaluationFunction(Color c);
    Value apply(const IPosition &pos);
};

// KR vs KP:
class KRKPEvaluationFunction : public EndgameEvaluationFunction
{
public:
    KRKPEvaluationFunction(Color c);
    Value apply(const IPosition &pos);
};

// KR vs KB:
class KRKBEvaluationFunction : public EndgameEvaluationFunction
{
public:
    KRKBEvaluationFunction(Color c);
    Value apply(const IPosition &pos);
};

// KR vs KN:
class KRKNEvaluationFunction : public EndgameEvaluationFunction
{
public:
    KRKNEvaluationFunction(Color c);
    Value apply(const IPosition &pos);
};

// KQ vs KR:
class KQKREvaluationFunction : public EndgameEvaluationFunction
{
public:
    KQKREvaluationFunction(Color c);
    Value apply(const IPosition &pos);
};

// KBB vs KN:
class KBBKNEvaluationFunction : public EndgameEvaluationFunction
{
public:
    KBBKNEvaluationFunction(Color C);
    Value apply(const IPosition &pos);
};

// K and two minors vs K and one or two minors:
class KmmKmEvaluationFunction : public EndgameEvaluationFunction
{
public:
    KmmKmEvaluationFunction(Color c);
    Value apply(const IPosition &pos);
};

/// Abstract base class for all evaluation scaling functions:

class ScalingFunction
{
public:
    ScalingFunction(Color c);
    virtual ~ScalingFunction() {}

    virtual ScaleFactor apply(const IPosition &pos) = 0;

protected:
    Color strongerSide, weakerSide;

    std::unique_ptr<IEvaluator> evaluatorNonPawnMaterial_{
        EvaluatorFactory::Create(0, EvaluatorFactory::IMPL::G22_QUICK_NON_PAWN_MATERIAL)};
};

/// Subclasses for various concrete endgames:

// KBP vs K:
class KBPKScalingFunction : public ScalingFunction
{
public:
    KBPKScalingFunction(Color c);
    ScaleFactor apply(const IPosition &pos);
};

// KQ vs KRP:
class KQKRPScalingFunction : public ScalingFunction
{
public:
    KQKRPScalingFunction(Color c);
    ScaleFactor apply(const IPosition &pos);
};

// KRP vs KR:
class KRPKRScalingFunction : public ScalingFunction
{
public:
    KRPKRScalingFunction(Color c);
    ScaleFactor apply(const IPosition &pos);
};

// KRPP vs KRP:
class KRPPKRPScalingFunction : public ScalingFunction
{
public:
    KRPPKRPScalingFunction(Color c);
    ScaleFactor apply(const IPosition &pos);
};

// King and pawns vs king:
class KPsKScalingFunction : public ScalingFunction
{
public:
    KPsKScalingFunction(Color c);
    ScaleFactor apply(const IPosition &pos);
};

// KBP vs KB:
class KBPKBScalingFunction : public ScalingFunction
{
public:
    KBPKBScalingFunction(Color c);
    ScaleFactor apply(const IPosition &pos);
};

// KBP vs KN:
class KBPKNScalingFunction : public ScalingFunction
{
public:
    KBPKNScalingFunction(Color c);
    ScaleFactor apply(const IPosition &pos);
};

// KNP vs K:
class KNPKScalingFunction : public ScalingFunction
{
public:
    KNPKScalingFunction(Color c);
    ScaleFactor apply(const IPosition &pos);
};

// KP vs KP:
class KPKPScalingFunction : public ScalingFunction
{
public:
    KPKPScalingFunction(Color c);
    ScaleFactor apply(const IPosition &pos);
};

////
//// Constants and variables
////

// Generic "mate lone king" eval:
extern KXKEvaluationFunction EvaluateKXK, EvaluateKKX;

// KBN vs K:
extern KBNKEvaluationFunction EvaluateKBNK, EvaluateKKBN;

// KP vs K:
extern KPKEvaluationFunction EvaluateKPK, EvaluateKKP;

// KR vs KP:
extern KRKPEvaluationFunction EvaluateKRKP, EvaluateKPKR;

// KR vs KB:
extern KRKBEvaluationFunction EvaluateKRKB, EvaluateKBKR;

// KR vs KN:
extern KRKNEvaluationFunction EvaluateKRKN, EvaluateKNKR;

// KQ vs KR:
extern KQKREvaluationFunction EvaluateKQKR, EvaluateKRKQ;

// KBB vs KN:
extern KBBKNEvaluationFunction EvaluateKBBKN, EvaluateKNKBB;

// K and two minors vs K and one or two minors:
extern KmmKmEvaluationFunction EvaluateKmmKm;

// KBP vs K:
extern KBPKScalingFunction ScaleKBPK, ScaleKKBP;

// KQ vs KRP:
extern KQKRPScalingFunction ScaleKQKRP, ScaleKRPKQ;

// KRP vs KR:
extern KRPKRScalingFunction ScaleKRPKR, ScaleKRKRP;

// KRPP vs KRP:
extern KRPPKRPScalingFunction ScaleKRPPKRP, ScaleKRPKRPP;

// King and pawns vs king:
extern KPsKScalingFunction ScaleKPsK, ScaleKKPs;

// KBP vs KB:
extern KBPKBScalingFunction ScaleKBPKB, ScaleKBKBP;

// KBP vs KN:
extern KBPKNScalingFunction ScaleKBPKN, ScaleKNKBP;

// KNP vs K:
extern KNPKScalingFunction ScaleKNPK, ScaleKKNP;

// KP vs KP:
extern KPKPScalingFunction ScaleKPKPw, ScaleKPKPb;

////
//// Prototypes
////

extern void init_bitbases();

} // namespace Glaurung

#endif // !defined(ENDGAME_H_INCLUDED)
