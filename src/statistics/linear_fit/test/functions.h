/*
Copyright (C) 2017-2026 Topological Manifold

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once

#include <src/com/error.h>
#include <src/com/random/pcg.h>
#include <src/statistics/linear_fit/linear_fit.h>

#include <algorithm>
#include <cstddef>
#include <random>
#include <vector>

namespace ns::statistics::linear_fit::test
{
template <typename T>
class PiecewiseFunction final
{
        std::vector<T> breakpoints_;
        std::vector<T> betas_;

public:
        PiecewiseFunction(const std::vector<T>& breakpoints, PCG& engine)
                : breakpoints_(breakpoints)
        {
                std::uniform_real_distribution<T> beta_d(-10, 10);

                const std::size_t count = breakpoints_.size() + 1;
                betas_.reserve(count);
                for (std::size_t i = 0; i < count; ++i)
                {
                        betas_.push_back(beta_d(engine));
                }

                ASSERT(betas_.size() == breakpoints_.size() + 1);
        }

        PiecewiseFunction(const std::vector<T>& breakpoints, const std::vector<T>& betas)
                : breakpoints_(std::move(breakpoints)),
                  betas_(std::move(betas))
        {
                ASSERT(betas_.size() == breakpoints_.size() + 1);
        }

        [[nodiscard]] T operator()(const T x) const
        {
                T res = betas_[0];
                for (std::size_t b = 0; b < breakpoints_.size(); ++b)
                {
                        if (x > breakpoints_[b])
                        {
                                res += betas_[b + 1] * (x - breakpoints_[b]);
                        }
                }
                return res;
        }
};

template <typename T>
class LineFunction final
{
        const linear_fit::Line<T> line_;

public:
        explicit LineFunction(const linear_fit::Line<T>& line)
                : line_(line)
        {
        }

        explicit LineFunction(PCG& engine)
                : line_{
                          .intercept = std::uniform_real_distribution<T>(-10, 10)(engine),
                          .slope = std::uniform_real_distribution<T>(-10, 10)(engine),
                  }
        {
        }

        [[nodiscard]] T operator()(const T x) const
        {
                return line_.intercept + line_.slope * x;
        }
};
}
