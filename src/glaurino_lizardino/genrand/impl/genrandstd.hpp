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

#ifndef GENRANDSTD_HPP
#define GENRANDSTD_HPP

#include "../igenrand.h"
#include <random>

namespace Glaurung {

class GenRandStd final : public IGenRand
{
public:
    virtual ~GenRandStd() = default;

    std::uint32_t genrand_uint32() override { return distU32_(rng_); }

    std::uint64_t genrand_uint64() override { return distU64_(rng_); }

private:
    std::mt19937 rng_{std::random_device{}()};

    std::uniform_int_distribution<std::uint32_t> distU32_{std::numeric_limits<std::uint32_t>::min(),
                                                          std::numeric_limits<std::uint32_t>::max()};

    std::uniform_int_distribution<std::uint64_t> distU64_{std::numeric_limits<std::uint64_t>::min(),
                                                          std::numeric_limits<std::uint64_t>::max()};

    GenRandStd() = default;

    friend class GenRandFactory;
};

} // namespace Glaurung

#endif // GENRANDSTD_HPP
