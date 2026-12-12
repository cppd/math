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
#include <cmath>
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
        PCG& engine)
{
        std::uniform_real_distribution<T> x_d(x_min, x_max);
        std::normal_distribution<T> noise_d(0, noise_stddev);

        std::vector<numerical::Vector<2, T>> res;
        res.reserve(count);

        for (std::size_t i = 0; i < count; ++i)
        {
                const T x = x_d(engine);
                const T y = f(x) + noise_d(engine);
                res.push_back({x, y});
        }

        return res;
}

template <typename T, typename F>
std::vector<numerical::Vector<2, T>> add_outliers(
        std::vector<numerical::Vector<2, T>> points,
        const F& f,
        const T x_min,
        const T x_max,
        const T outlier_probability,
        const T outlier_min,
        const T outlier_max,
        PCG& engine)
{
        const std::size_t outlier_count = std::lround(points.size() * outlier_probability / (1 - outlier_probability));

        std::uniform_real_distribution<T> x_d(x_min, x_max);
        std::uniform_real_distribution<T> outlier_d(outlier_min, outlier_max);

        for (std::size_t i = 0; i < outlier_count; ++i)
        {
                const T x = x_d(engine);
                const T y = f(x) + outlier_d(engine);
                points.push_back({x, y});
        }

        std::ranges::shuffle(points, engine);

        return points;
}
}

template <typename T>
struct LineData final
{
        LineFunction<T> f_etalon;
        std::vector<numerical::Vector<2, T>> points;
        std::vector<numerical::Vector<2, T>> outliers;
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

        const std::vector<numerical::Vector<2, T>> points =
                impl::line_points(f_etalon, x_min, x_max, noise_stddev, data_size, engine);

        const std::vector<numerical::Vector<2, T>> outliers = impl::add_outliers(
                points, f_etalon, x_min, x_max, outlier_probability, outlier_min, outlier_max, engine);

        const std::vector<numerical::Vector<2, T>> medians = linear_fit::filter_points_medians(outliers, gate);

        const std::vector<numerical::Vector<2, T>> theil_sen = linear_fit::filter_points_theil_sen(outliers, gate);

        return {
                .f_etalon = f_etalon,
                .points = points,
                .outliers = outliers,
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
        std::vector<numerical::Vector<2, T>> outliers;
        std::vector<numerical::Vector<2, T>> medians;
        std::vector<numerical::Vector<2, T>> theil_sen;
};

template <typename T>
PiecewiseData<T> create_piecewise_data(const std::size_t segment_data_size, const T outlier_probability, PCG& engine)
{
        namespace impl = data_implementation;

        using Urd = std::uniform_real_distribution<T>;

        const T x_min = Urd(-100, -99)(engine);
        const T x_max = Urd(99, 100)(engine);

        const std::size_t data_size = 4 * segment_data_size;

        const std::vector<T> breakpoints_etalon{
                x_min,
                Urd(-51, -49)(engine),
                Urd(-1, 1)(engine),
                Urd(49, 51)(engine),
        };

        const std::vector<T> breakpoints_result{
                x_min,
                Urd(-55, -45)(engine),
                Urd(-5, 5)(engine),
                Urd(45, 55)(engine),
        };

        const std::vector<T> betas = [&]
        {
                std::vector<T> res;
                T sum = 0;
                res.push_back(Urd(-10.0, 10.0)(engine));
                res.push_back(Urd(-2.0, 2.0)(engine));
                sum += res.back();
                res.push_back(Urd(-0.25, 0.25)(engine) * sum);
                sum += res.back();
                res.push_back(Urd(-0.25, 0.25)(engine) * sum);
                sum += res.back();
                res.push_back(Urd(-0.25, 0.25)(engine) * sum);
                return res;
        }();

        const T noise_stddev = 1;

        const T gate = 4;
        const T outlier_min = -5;
        const T outlier_max = 50;

        const PiecewiseFunction<T> f_etalon(breakpoints_etalon, betas);

        const std::vector<numerical::Vector<2, T>> points =
                impl::line_points(f_etalon, x_min, x_max, noise_stddev, data_size, engine);

        const std::vector<numerical::Vector<2, T>> outliers = impl::add_outliers(
                points, f_etalon, x_min, x_max, outlier_probability, outlier_min, outlier_max, engine);

        const std::vector<numerical::Vector<2, T>> medians =
                linear_fit::filter_points_medians(outliers, breakpoints_result, gate);

        const std::vector<numerical::Vector<2, T>> theil_sen =
                linear_fit::filter_points_theil_sen(outliers, breakpoints_result, gate);

        return {
                .f_etalon = f_etalon,
                .breakpoints = breakpoints_result,
                .points = points,
                .outliers = outliers,
                .medians = medians,
                .theil_sen = theil_sen,
        };
}
}
