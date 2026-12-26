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

#include "functions.h"

#include <src/com/random/pcg.h>
#include <src/numerical/vector_object.h>

#include <cstddef>
#include <vector>

namespace ns::statistics::linear_fit::test
{
template <typename T>
struct LineData final
{
        LineFunction<T> f_etalon;
        std::vector<numerical::Vector<2, T>> points;
};

template <typename T>
[[nodiscard]] LineData<T> create_line_data(std::size_t data_size, T outlier_probability, PCG& engine);

template <typename T>
struct PiecewiseData final
{
        PiecewiseFunction<T> f_etalon;
        std::vector<T> breakpoints;
        std::vector<numerical::Vector<2, T>> points;
};

template <typename T>
[[nodiscard]] PiecewiseData<T> create_piecewise_data(std::size_t segment_data_size, T outlier_probability, PCG& engine);
}
