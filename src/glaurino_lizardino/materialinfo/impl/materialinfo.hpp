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

#ifndef IMATERIALINFO_HPP
#define IMATERIALINFO_HPP

#include "../imaterialinfo.h"
#include <array>

namespace Glaurung {

class MaterialInfo final : public IMaterialInfo
{
    friend class MaterialInfoFactory;

public:
    virtual ~MaterialInfo() = default;

    Value mg_value() const override { return info_.mgValue_; }
    Value eg_value() const override { return info_.egValue_; }

    ScaleFactor scale_factor(const Position &pos, const Color c) const override
    {
        if (info_.scalingFunction_[std::to_underlying(c)] != nullptr) {
            const ScaleFactor sf{info_.scalingFunction_[std::to_underlying(c)]->apply(pos)};
            if (sf != SCALE_FACTOR_NONE) {
                return sf;
            }
        }
        return info_.factor_[std::to_underlying(c)];
    }

    std::int32_t space_weight() const override { return info_.spaceWeight_; }

    bool specialized_eval_exists() const override { return (info_.evaluationFunction_ != nullptr); }

    Value evaluate(const Position &pos) const override
    {
        assert(specialized_eval_exists());
        return info_.evaluationFunction_->apply(pos);
    }

private:
    const Position::materialKey key_;
    const IMaterialInfo::info info_;

    MaterialInfo(const Position::materialKey &key, const IMaterialInfo::info &info)
        : key_(key)
        , info_(info)
    {}
};

} // namespace Glaurung

#endif // IMATERIALINFO_HPP
