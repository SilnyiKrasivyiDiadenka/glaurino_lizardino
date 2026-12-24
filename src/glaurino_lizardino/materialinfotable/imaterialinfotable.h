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

#ifndef IMATERIALINFOTABLE_H
#define IMATERIALINFOTABLE_H

#include "../../glaurino_lizardino/position/iposition.h"
#include "../materialinfo/imaterialinfo.h"

namespace Glaurung {

/// The MaterialInfoTable class represents a pawn hash table.  It is basically
/// just an array of MaterialInfo objects and a few methods for accessing these
/// objects.  The most important method is get_material_info, which looks up a
/// position in the table and returns a pointer to a MaterialInfo object.

class IMaterialInfoTable
{
public:
    virtual ~IMaterialInfoTable() = default;

    /// MaterialInfoTable::clear() clears a material hash table
    virtual void clear() = 0;

    /// MaterialInfoTable::get_material_info() takes a position object as input,
    /// computes or looks up a MaterialInfo object, and returns a pointer to it.
    /// If the material configuration is not already present in the table, it
    /// is stored there, so we don't have to recompute everything when the
    /// same material configuration occurs again.
    virtual IMaterialInfo &get_material_info(const IPosition &pos) = 0;

protected:
    struct materialKey
    {
        std::uint8_t whitePawnsCount{0};
        std::uint8_t whiteKnightsCount{0};
        std::uint8_t whiteBishopsCount{0};
        std::uint8_t whiteRooksCount{0};
        std::uint8_t whiteQueensCount{0};
        std::uint8_t blackPawnsCount{0};
        std::uint8_t blackKnightsCount{0};
        std::uint8_t blackBishopsCount{0};
        std::uint8_t blackRooksCount{0};
        std::uint8_t blackQueensCount{0};

        auto operator<=>(const materialKey &other) const = default;
        bool operator==(const materialKey &other) const = default;
    };

    struct materialKeyHash
    {
        std::size_t operator()(const materialKey &key) const
        {
            struct
            {
                std::uint64_t whitePawnsCount : 6 {0};
                std::uint64_t whiteKnightsCount : 6 {0};
                std::uint64_t whiteBishopsCount : 6 {0};
                std::uint64_t whiteRooksCount : 6 {0};
                std::uint64_t whiteQueensCount : 6 {0};
                std::uint64_t blackPawnsCount : 6 {0};
                std::uint64_t blackKnightsCount : 6 {0};
                std::uint64_t blackBishopsCount : 6 {0};
                std::uint64_t blackRooksCount : 6 {0};
                std::uint64_t blackQueensCount : 6 {0};
                std::uint64_t pad : 4 {0};
            } materialKeyBits{.whitePawnsCount = key.whitePawnsCount,
                              .whiteKnightsCount = key.whiteKnightsCount,
                              .whiteBishopsCount = key.whiteBishopsCount,
                              .whiteRooksCount = key.whiteRooksCount,
                              .whiteQueensCount = key.whiteQueensCount,
                              .blackPawnsCount = key.blackPawnsCount,
                              .blackKnightsCount = key.blackKnightsCount,
                              .blackBishopsCount = key.blackBishopsCount,
                              .blackRooksCount = key.blackRooksCount,
                              .blackQueensCount = key.blackQueensCount};
            const std::uint64_t key64{std::bit_cast<std::uint64_t>(materialKeyBits)};
            if constexpr (sizeof(std::size_t) >= sizeof(std::uint64_t)) {
                return key64;
            } else {
                std::size_t result{0};
                auto keyTmp{key64};
                while (keyTmp != 0) {
                    result ^= static_cast<std::size_t>(keyTmp);
                    keyTmp >>= std::numeric_limits<std::size_t>::digits;
                }
                return result;
            }
        }
    };
};

} // namespace Glaurung

#endif // IMATERIALINFOTABLE_H
