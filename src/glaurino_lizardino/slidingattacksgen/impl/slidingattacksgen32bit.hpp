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

#ifndef SLIDINGATTACKSGEN32BIT_HPP
#define SLIDINGATTACKSGEN32BIT_HPP

#include "../../../bitboard.h"
#include "../../../piece.h"
#include "../islidingattacksgen.h"
#include <array>
#include <bit>
#include <ranges>

namespace Glaurung {

class SlidingAttacksGen32Bit final : public ISlidingAttacksGen
{
    friend class SlidingAttacksGenFactory;

public:
    virtual ~SlidingAttacksGen32Bit() = default;

    Bitboard rook_attacks_bb(Square s, Bitboard blockers) const override
    {
        const Bitboard b{blockers & rook_.mask[s]};
        return rook_
            .attacks[rook_.attackIndex[s]
                     + (static_cast<std::uint32_t>(
                            static_cast<std::uint32_t>(b) * static_cast<std::uint32_t>(RMult[s])
                            ^ static_cast<std::uint32_t>(b >> 32)
                                  * static_cast<std::uint32_t>(RMult[s] >> 32))
                        >> RShift[s])];
    }

    Bitboard bishop_attacks_bb(Square s, Bitboard blockers) const override
    {
        const Bitboard b{blockers & bishop_.mask[s]};
        return bishop_
            .attacks[bishop_.attackIndex[s]
                     + (static_cast<std::uint32_t>(
                            (static_cast<std::uint32_t>(b) * static_cast<std::uint32_t>(BMult[s]))
                            ^ (static_cast<std::uint32_t>(b >> 32)
                               * static_cast<std::uint32_t>(BMult[s] >> 32)))
                        >> BShift[s])];
    }

    Bitboard queen_attacks_bb(const Square s, const Bitboard blockers) const override
    {
        return rook_attacks_bb(s, blockers) | bishop_attacks_bb(s, blockers);
    }

private:
    struct precomputedAttacks
    {
        std::array<Bitboard, 64> mask{};
        std::array<std::uint32_t, 64> attackIndex{};
        std::array<Bitboard, 0x19000> attacks{};
    };

    static constexpr std::array<std::uint64_t, 64> RMult{
        0xd7445cdec88002c0ULL, 0xd0a505c1f2001722ULL, 0xe065d1c896002182ULL, 0x9a8c41e75a000892ULL,
        0x8900b10c89002aa8ULL, 0x9b28d1c1d60005a2ULL, 0x15d6c88de002d9aULL,  0xb1dbfc802e8016a9ULL,
        0x149a1042d9d60029ULL, 0xb9c08050599e002fULL, 0x132208c3af300403ULL, 0xc1000ce2e9c50070ULL,
        0x9d9aa13c99020012ULL, 0xb6b078daf71e0046ULL, 0x9d880182fb6e002eULL, 0x52889f467e850037ULL,
        0xda6dc008d19a8480ULL, 0x468286034f902420ULL, 0x7140ac09dc54c020ULL, 0xd76ffffa39548808ULL,
        0xea901c4141500808ULL, 0xc91004093f953a02ULL, 0x2882afa8f6bb402ULL,  0xaebe335692442c01ULL,
        0xe904a22079fb91eULL,  0x13a514851055f606ULL, 0x76c782018c8fe632ULL, 0x1dc012a9d116da06ULL,
        0x3c9e0037264fffa6ULL, 0x2036002853c6e4a2ULL, 0xe3fe08500afb47d4ULL, 0xf38af25c86b025c2ULL,
        0xc0800e2182cf9a40ULL, 0x72002480d1f60673ULL, 0x2500200bae6e9b53ULL, 0xc60018c1eefca252ULL,
        0x600590473e3608aULL,  0x46002c4ab3fe51b2ULL, 0xa200011486bcc8d2ULL, 0xb680078095784c63ULL,
        0x2742002639bf11aeULL, 0xc7d60021a5bdb142ULL, 0xc8c04016bb83d820ULL, 0xbd520028123b4842ULL,
        0x9d1600344ac2a832ULL, 0x6a808005631c8a05ULL, 0x604600a148d5389aULL, 0xe2e40103d40dea65ULL,
        0x945b5a0087c62a81ULL, 0x12dc200cd82d28eULL,  0x2431c600b5f9ef76ULL, 0xfb142a006a9b314aULL,
        0x6870e00a1c97d62ULL,  0x2a9db2004a2689a2ULL, 0xd3594600caf5d1a2ULL, 0xee0e4900439344a7ULL,
        0x89c4d266ca25007aULL, 0x3e0013a2743f97e3ULL, 0x180e31a0431378aULL,  0x3a9e465a4d42a512ULL,
        0x98d0a11a0c0d9cc2ULL, 0x8e711c1aba19b01eULL, 0x8dcdc836dd201142ULL, 0x5ac08a4735370479ULL,
    };

    static constexpr std::array<std::uint8_t, 64> RShift{20, 21, 21, 21, 21, 21, 21, 20, 21, 22, 22,
                                                         22, 22, 22, 22, 21, 21, 22, 22, 22, 22, 22,
                                                         22, 21, 21, 22, 22, 22, 22, 22, 22, 21, 21,
                                                         22, 22, 22, 22, 22, 22, 21, 21, 22, 22, 22,
                                                         22, 22, 22, 21, 21, 22, 22, 22, 22, 22, 22,
                                                         21, 20, 21, 21, 21, 21, 21, 21, 20};

    static constexpr std::array<std::array<std::int8_t, 2>, 4> RDeltas{
        {{0, 1}, {0, -1}, {1, 0}, {-1, 0}}};

    static constexpr std::array<std::uint64_t, 64> BMult{
        0x54142844c6a22981ULL, 0x710358a6ea25c19eULL, 0x704f746d63a4a8dcULL, 0xbfed1a0b80f838c5ULL,
        0x90561d5631e62110ULL, 0x2804260376e60944ULL, 0x84a656409aa76871ULL, 0xf0267f64c28b6197ULL,
        0x70764ebb762f0585ULL, 0x92aa09e0cfe161deULL, 0x41ee1f6bb266f60eULL, 0xddcbf04f6039c444ULL,
        0x5a3fab7bac0d988aULL, 0xd3727877fa4eaa03ULL, 0xd988402d868ddaaeULL, 0x812b291afa075c7cULL,
        0x94faf987b685a932ULL, 0x3ed867d8470d08dbULL, 0x92517660b8901de8ULL, 0x2d97e43e058814b4ULL,
        0x880a10c220b25582ULL, 0xc7c6520d1f1a0477ULL, 0xdbfc7fbcd7656aa6ULL, 0x78b1b9bfb1a2b84fULL,
        0x2f20037f112a0bc1ULL, 0x657171ea2269a916ULL, 0xc08302b07142210eULL, 0x880a4403064080bULL,
        0x3602420842208c00ULL, 0x852800dc7e0b6602ULL, 0x595a3fbbaa0f03b2ULL, 0x9f01411558159d5eULL,
        0x2b4a4a5f88b394f2ULL, 0x4afcbffc292dd03aULL, 0x4a4094a3b3f10522ULL, 0xb06f00b491f30048ULL,
        0xd5b3820280d77004ULL, 0x8b2e01e7c8e57a75ULL, 0x2d342794e886c2e6ULL, 0xc302c410cde21461ULL,
        0x111f426f1379c274ULL, 0xe0569220abb31588ULL, 0x5026d3064d453324ULL, 0xe2076040c343cd8aULL,
        0x93efd1e1738021eeULL, 0xb680804bed143132ULL, 0x44e361b21986944cULL, 0x44c60170ef5c598cULL,
        0xf4da475c195c9c94ULL, 0xa3afbb5f72060b1dULL, 0xbc75f410e41c4ffcULL, 0xb51c099390520922ULL,
        0x902c011f8f8ec368ULL, 0x950b56b3d6f5490aULL, 0x3909e0635bf202d0ULL, 0x5744f90206ec10ccULL,
        0xdc59fd76317abbc1ULL, 0x881c7c67fcbfc4f6ULL, 0x47ca41e7e440d423ULL, 0xeb0c88112048d004ULL,
        0x51c60e04359aef1aULL, 0x1aa1fe0e957a5554ULL, 0xdd9448db4f5e3104ULL, 0xdc01f6dca4bebbdcULL,
    };

    static constexpr std::array<std::uint8_t, 64> BShift{26, 27, 27, 27, 27, 27, 27, 26, 27, 27, 27,
                                                         27, 27, 27, 27, 27, 27, 27, 25, 25, 25, 25,
                                                         27, 27, 27, 27, 25, 23, 23, 25, 27, 27, 27,
                                                         27, 25, 23, 23, 25, 27, 27, 27, 27, 25, 25,
                                                         25, 25, 27, 27, 27, 27, 27, 27, 27, 27, 27,
                                                         27, 26, 27, 27, 27, 27, 27, 27, 26};

    static constexpr std::array<std::array<std::int8_t, 2>, 4> BDeltas{
        {{1, 1}, {-1, 1}, {1, -1}, {-1, -1}}};

    static const precomputedAttacks rook_;
    static const precomputedAttacks bishop_;

    SlidingAttacksGen32Bit() = default;

    static constexpr precomputedAttacks ComputeRooks()
    {
        precomputedAttacks result{};
        init_sliding_attacks(result.attacks, result.attackIndex, result.mask, RShift, RMult, RDeltas);
        return result;
    }

    static constexpr precomputedAttacks ComputeBishops()
    {
        precomputedAttacks result{};
        init_sliding_attacks(result.attacks, result.attackIndex, result.mask, BShift, BMult, BDeltas);
        return result;
    }

    static constexpr void init_sliding_attacks(
        std::array<Bitboard, 0x19000> &attacks,
        std::array<std::uint32_t, 64> &attackIndex,
        std::array<Bitboard, 64> &mask,
        const std::array<std::uint8_t, 64> &shift,
        const std::array<std::uint64_t, 64> &mult,
        const std::array<std::array<std::int8_t, 2>, 4> &deltas)
    {
        std::uint32_t index{0};
        for (const Square s : GetAllSquaresRange()) {
            attackIndex[s] = index;
            mask[s] = sliding_attacks(s, 0, deltas, 1, 6, 1, 6);
            const std::uint32_t j{std::uint32_t{1} << ((64 - shift[s]) & 31)};
            for (const std::uint32_t k : std::views::iota(0u, j)) {
                const Bitboard b{index_to_bitboard(k, mask[s])};
                attacks[index
                        + (static_cast<std::uint32_t>(
                               (static_cast<std::uint32_t>(b) * static_cast<std::uint32_t>(mult[s]))
                               ^ (static_cast<std::uint32_t>(b >> 32)
                                  * static_cast<std::uint32_t>(mult[s] >> 32)))
                           >> shift[s])] = sliding_attacks(s, b, deltas);
            }
            index += j;
        }
    }

    static constexpr Bitboard sliding_attacks(Square sq,
                                              Bitboard block,
                                              const std::array<std::array<std::int8_t, 2>, 4> &deltas,
                                              std::uint8_t fmin = 0,
                                              std::uint8_t fmax = 7,
                                              std::uint8_t rmin = 0,
                                              std::uint8_t rmax = 7)
    {
        Bitboard result{EmptyBoardBB};
        const std::int8_t sqFile{static_cast<std::int8_t>(square_file(sq))};
        const std::int8_t sqRank{static_cast<std::int8_t>(square_rank(sq))};
        for (const auto delta : deltas) {
            const auto dx{delta[0]};
            const auto dy{delta[1]};
            std::int8_t f{static_cast<std::int8_t>(sqFile + dx)};
            std::int8_t r{static_cast<std::int8_t>(sqRank + dy)};
            while (((dx == 0) || ((f >= fmin) && (f <= fmax)))
                   && ((dy == 0) || ((r >= rmin) && (r <= rmax)))) {
                const auto newSquare{make_square(static_cast<File>(f), static_cast<Rank>(r))};
                result |= set_mask_bb(newSquare);
                if (block & set_mask_bb(newSquare)) {
                    break;
                }
                f += dx;
                r += dy;
            }
        }
        return result;
    }

    static constexpr Bitboard index_to_bitboard(const std::uint64_t index, const Bitboard mask)
    {
        auto tmpMask{mask};
        Bitboard result{EmptyBoardBB};
        for (const std::uint8_t i : std::views::iota(0, std::popcount(mask))) {
            const Square s{pop_1st_bit(tmpMask)};
            if (index & (std::uint64_t{1} << i)) {
                result |= set_mask_bb(s);
            }
        }
        return result;
    }

    static constexpr Square pop_1st_bit(Bitboard &b)
    {
        const Square result = static_cast<Square>(std::countr_zero(b));
        b &= (b - 1);
        return result;
    }
};

constexpr SlidingAttacksGen32Bit::precomputedAttacks SlidingAttacksGen32Bit::rook_{
    SlidingAttacksGen32Bit::ComputeRooks()};

constexpr SlidingAttacksGen32Bit::precomputedAttacks SlidingAttacksGen32Bit::bishop_{
    SlidingAttacksGen32Bit::ComputeBishops()};

} // namespace Glaurung

#endif // SLIDINGATTACKSGEN32BIT_HPP
