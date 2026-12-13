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

#ifndef TTENTRYCSUM_HPP
#define TTENTRYCSUM_HPP

#include "../ittentry.h"
#include <bit>

namespace Glaurung {

class TTEntryCsum : public ITTEntry
{
    friend class TTEntryFactory;

public:
    virtual ~TTEntryCsum() = default;

    packedData Pack(const TTEntryData &dataStr) const override
    {
        entryBits entry{.key = dataStr.key,
                        .value = dataStr.value,
                        .valueType = static_cast<std::uint8_t>(dataStr.valueType),
                        .depth = dataStr.depth,
                        .movePacked = dataStr.movePacked,
                        .generation = dataStr.generation};
        entry.UpdateChecksum();
        assert(entry.value == dataStr.value);
        assert(entry.depth == dataStr.depth);
        return std::bit_cast<packedData>(entry);
    }

    TTEntryData Unpack(const packedData &data) const override
    {
        const entryBits entry{std::bit_cast<entryBits>(data)};
        if (entry.VerifyChecksum()) {
            return {.key = entry.key,
                    .value = static_cast<Value>(entry.value),
                    .valueType = static_cast<ValueType>(entry.valueType),
                    .depth = static_cast<Depth>(entry.depth),
                    .movePacked = entry.movePacked,
                    .generation = entry.generation};
        } else {
            return {};
        }
    }

private:
    struct entryBits
    {
        std::uint64_t key : 64 {0};
        std::int64_t value : 16 {0};
        std::uint64_t valueType : 2 {0};
        std::int64_t depth : 16 {0};
        std::uint64_t movePacked : 17 {0};
        std::uint64_t generation : 9 {0};
        std::uint64_t checksum : 4 {0};

        bool VerifyChecksum() const { return checksum == Checksum(); }

        void UpdateChecksum() { checksum = Checksum(); }

        std::uint64_t Checksum() const
        {
            const std::uint64_t fullChecksum{key ^ value ^ valueType ^ depth ^ movePacked
                                             ^ generation};
            return (fullChecksum & 0b1111) ^ ((fullChecksum >> 4) & 0b1111)
                   ^ ((fullChecksum >> 8) & 0b1111) ^ ((fullChecksum >> 12) & 0b1111)
                   ^ ((fullChecksum >> 16) & 0b1111) ^ ((fullChecksum >> 20) & 0b1111)
                   ^ ((fullChecksum >> 24) & 0b1111) ^ ((fullChecksum >> 28) & 0b1111)
                   ^ ((fullChecksum >> 32) & 0b1111) ^ ((fullChecksum >> 36) & 0b1111)
                   ^ ((fullChecksum >> 40) & 0b1111) ^ ((fullChecksum >> 44) & 0b1111)
                   ^ ((fullChecksum >> 48) & 0b1111) ^ ((fullChecksum >> 52) & 0b1111)
                   ^ ((fullChecksum >> 56) & 0b1111) ^ ((fullChecksum >> 60) & 0b1111);
        }
    };

    TTEntryCsum() = default;
};

} // namespace Glaurung

#endif // TTENTRYCSUM_HPP
