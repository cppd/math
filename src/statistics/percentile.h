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

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <type_traits>
#include <vector>

namespace ns::statistics
{
template <typename T>
[[nodiscard]] T percentile(std::vector<T>* const data, const T percentile)
{
        static_assert(std::is_floating_point_v<T>);

        if (!data || data->empty())
        {
                error("No data for percentile");
        }

        if (!(percentile >= 0 && percentile <= 100))
        {
                error("Percentile " + to_string(percentile) + " must be in the range [0, 100]");
        }

        const long double r = (static_cast<long double>(percentile) / 100) * (data->size() - 1);
        const std::size_t low = std::floor(r);
        const std::size_t high = std::ceil(r);

        std::ranges::nth_element(*data, data->begin() + low);

        const T low_value = (*data)[low];

        if (low == high)
        {
                return low_value;
        }

        const T high_value = *std::min_element(data->begin() + high, data->end());
        const T t = r - low;
        return std::lerp<T>(low_value, high_value, t);
}
}
