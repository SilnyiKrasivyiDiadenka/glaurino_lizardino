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

#ifndef MOVEGEN_H
#define MOVEGEN_H

#include "../../popbit/popbitfactory.h"
#include "../../slidingattacksgen/slidingattacksgenfactory.h"
#include "../imovegen.h"

namespace Glaurung {

class MoveGen final : public IMoveGen
{
    friend class MoveGenFactory;

public:
    virtual ~MoveGen() = default;

    MoveList generate_captures(const IPosition &pos) const override;
    MoveList generate_noncaptures(const IPosition &pos) const override;
    MoveList generate_checks(const IPosition &pos, const Bitboard dc) const override;
    MoveList generate_evasions(const IPosition &pos) const override;
    MoveList generate_legal_moves(const IPosition &pos) const override;
    std::unique_ptr<IMove> generate_move_if_legal(const IPosition &pos,
                                                  const IMove &m,
                                                  const Bitboard pinned) const override;

private:
    std::unique_ptr<IPopBit> popBit = PopBitFactory::Create();
    std::unique_ptr<ISlidingAttacksGen> slidingAttacks{SlidingAttacksGenFactory::Create()};

    MoveGen() = default;

    MoveList generate_white_pawn_captures(const IPosition &pos) const;
    MoveList generate_black_pawn_captures(const IPosition &pos) const;
    MoveList generate_white_pawn_noncaptures(const IPosition &pos) const;
    MoveList generate_black_pawn_noncaptures(const IPosition &pos) const;
    MoveList generate_knight_moves(const IPosition &pos,
                                   const Color side,
                                   const Bitboard target) const;
    MoveList generate_bishop_moves(const IPosition &pos,
                                   const Color side,
                                   const Bitboard target) const;
    MoveList generate_rook_moves(const IPosition &pos,
                                 const Color side,
                                 const Bitboard target) const;
    MoveList generate_queen_moves(const IPosition &pos,
                                  const Color side,
                                  const Bitboard target) const;
    MoveList generate_king_moves(const IPosition &pos,
                                 const Square from,
                                 const Bitboard target) const;
    MoveList generate_castle_moves(const IPosition &pos, const Color us) const;
};

} // namespace Glaurung

#endif // MOVEGEN_H
