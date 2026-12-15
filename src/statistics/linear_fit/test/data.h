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
#include <src/statistics/linear_fit/linear_filter.h>

#include <algorithm>
#include <cstddef>
#include <random>
#include <vector>

namespace ns::statistics::linear_fit::test
{
namespace data_implementation
{
template <typename T, typename F>
std::vector<numerical::Vector<2, T>> line_points(
        const F& f,
        const T x_min,
        const T x_max,
        const T noise_stddev,
        const std::size_t count,
        const T outlier_probability,
        const T outlier_min,
        const T outlier_max,
        PCG& engine)
{
        std::uniform_real_distribution<T> x_d(x_min, x_max);
        std::normal_distribution<T> noise_d(0, noise_stddev);
        std::uniform_real_distribution<T> outlier_d(outlier_min, outlier_max);
        std::bernoulli_distribution outlier_p(outlier_probability);

        std::vector<numerical::Vector<2, T>> res;
        res.reserve(count);
        for (std::size_t i = 0; i < count; ++i)
        {
                const T x = x_d(engine);
                const T y = f(x) + (outlier_p(engine) ? outlier_d(engine) : noise_d(engine));
                res.push_back({x, y});
        }
        return res;
}
}

template <typename T>
struct LineData final
{
        LineFunction<T> f_etalon;
        std::vector<numerical::Vector<2, T>> points;
        std::vector<numerical::Vector<2, T>> medians;
        std::vector<numerical::Vector<2, T>> theil_sen;
};

template <typename T>
LineData<T> create_line_data(const std::size_t data_size, const T outlier_probability, PCG& engine)
{
        namespace impl = data_implementation;

        const LineFunction<T> f_etalon({
                .intercept = std::uniform_real_distribution<T>(-10, 10)(engine),
                .slope = std::uniform_real_distribution<T>(-2, 2)(engine),
        });

        const T x_min = std::uniform_real_distribution<T>(-100, -99)(engine);
        const T x_max = std::uniform_real_distribution<T>(99, 100)(engine);

        const T noise_stddev = 1;

        const T gate = 4;
        const T outlier_min = -5;
        const T outlier_max = 50;

        const std::vector<numerical::Vector<2, T>> points = impl::line_points(
                f_etalon, x_min, x_max, noise_stddev, data_size, outlier_probability, outlier_min, outlier_max, engine);

        const std::vector<numerical::Vector<2, T>> medians = linear_fit::filter_points_medians(points, gate);

        const std::vector<numerical::Vector<2, T>> theil_sen = linear_fit::filter_points_theil_sen(points, gate);

        return {
                .f_etalon = f_etalon,
                .points = points,
                .medians = medians,
                .theil_sen = theil_sen,
        };
}

template <typename T>
struct PiecewiseData final
{
        PiecewiseFunction<T> f_etalon;
        std::vector<T> breakpoints;
        std::vector<numerical::Vector<2, T>> points;
        std::vector<numerical::Vector<2, T>> medians;
        std::vector<numerical::Vector<2, T>> theil_sen;
};

template <typename T>
PiecewiseData<T> create_piecewise_data(const std::size_t segment_data_size, const T outlier_probability, PCG& engine)
{
        namespace impl = data_implementation;

        using Distribution = std::uniform_real_distribution<T>;

        const T x_min = Distribution(-100, -99)(engine);
        const T x_max = Distribution(99, 100)(engine);

        const std::vector<T> breakpoints_etalon = [&]
        {
                std::vector<T> res;
                res.push_back(x_min);
                const int count = std::uniform_int_distribution<int>(0, 5)(engine);
                Distribution d(-98, 98);
                for (int i = 0; i < count; ++i)
                {
                        res.push_back(d(engine));
                }
                std::ranges::sort(res);
                return res;
        }();

        const std::vector<T> betas_etalon = [&]
        {
                std::vector<T> res;
                std::bernoulli_distribution bd(0.5);
                res.push_back(Distribution(-10.0, 10.0)(engine));
                res.push_back(Distribution(0.8, 1.2)(engine));
                if (bd(engine))
                {
                        res.back() = -res.back();
                }
                for (std::size_t i = 1; i < breakpoints_etalon.size(); ++i)
                {
                        res.push_back(Distribution(-0.1, 0.1)(engine));
                }
                return res;
        }();

        const std::vector<T> breakpoints_result{
                x_min,
                Distribution(-51, -49)(engine),
                Distribution(-1, 1)(engine),
                Distribution(49, 51)(engine),
        };

        const std::size_t data_size = segment_data_size * breakpoints_result.size();

        const T noise_stddev = 1;

        const T gate = 4;
        const T outlier_min = -5;
        const T outlier_max = 50;

        const PiecewiseFunction<T> f_etalon(breakpoints_etalon, betas_etalon);

        const std::vector<numerical::Vector<2, T>> points = impl::line_points(
                f_etalon, x_min, x_max, noise_stddev, data_size, outlier_probability, outlier_min, outlier_max, engine);

        const std::vector<numerical::Vector<2, T>> medians =
                linear_fit::filter_points_medians(points, breakpoints_result, gate);

        const std::vector<numerical::Vector<2, T>> theil_sen =
                linear_fit::filter_points_theil_sen(points, breakpoints_result, gate);

        return {
                .f_etalon = f_etalon,
                .breakpoints = breakpoints_result,
                .points = points,
                .medians = medians,
                .theil_sen = theil_sen,
        };
}
}
