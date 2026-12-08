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

#include "data.h"
#include "functions.h"
#include "type.h"

#include <src/com/error.h>
#include <src/com/log.h>
#include <src/com/random/pcg.h>
#include <src/numerical/vector_object.h>
#include <src/statistics/linear_fit/linear_fit.h>
#include <src/test/test.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <vector>

namespace ns::statistics::linear_fit::test
{
namespace
{
template <typename T>
void max(const T& data, T& max)
{
        for (const auto& [key, value] : data)
        {
                const auto iter = max.find(key);
                if (iter == max.cend())
                {
                        max.emplace(key, value);
                        continue;
                }
                iter->second = std::max(iter->second, value);
        }
}

template <typename T, typename F>
T compute_rmse(const std::vector<numerical::Vector<2, T>>& points, const F& f1, const F& f2)
{
        T sum = 0;
        for (const numerical::Vector<2, T>& p : points)
        {
                const T x = p[0];
                const T d = f1(x) - f2(x);
                sum += d * d;
        }
        return std::sqrt(sum / points.size());
}

template <typename T, typename F>
T compute_distance(const std::vector<numerical::Vector<2, T>>& points, const F& f, const F& f_etalon, const T stddev)
{
        const T rmse = compute_rmse(points, f, f_etalon);
        return rmse / stddev;
}

template <typename T>
T qr_line(const std::vector<numerical::Vector<2, T>>& points, const LineFunction<T>& f_etalon, const T stddev)
{
        const linear_fit::Line line = linear_fit::linear_fit_qr(points);
        const LineFunction f(line);
        return compute_distance(points, f, f_etalon, stddev);
}

template <typename T>
T theil_sen(const std::vector<numerical::Vector<2, T>>& points, const LineFunction<T>& f_etalon, const T stddev)
{
        const linear_fit::Line line = linear_fit::linear_fit_theil_sen(points);
        const LineFunction f(line);
        return compute_distance(points, f, f_etalon, stddev);
}

template <typename T>
T medians(const std::vector<numerical::Vector<2, T>>& points, const LineFunction<T>& f_etalon, const T stddev)
{
        const linear_fit::Line line = linear_fit::linear_fit_medians(points);
        const LineFunction f(line);
        return compute_distance(points, f, f_etalon, stddev);
}

template <typename T>
T qr_piecewise(
        const std::vector<numerical::Vector<2, T>>& points,
        const PiecewiseFunction<T>& f_etalon,
        const std::vector<T>& breakpoints,
        const T stddev)
{
        const std::vector<T> betas_s = linear_fit::linear_fit_qr_piecewise(points, breakpoints);
        const PiecewiseFunction<T> f(breakpoints, betas_s);
        return compute_distance(points, f, f_etalon, stddev);
}

template <typename T>
void check_distances(
        const T outlier_probability,
        const std::unordered_map<Type, T>& distances,
        const std::unordered_map<Type, T>& limits)
{
        for (const auto& [type, max] : limits)
        {
                const auto iter = distances.find(type);
                ASSERT(iter != distances.cend());

                const T distance = iter->second;
                if (distance <= max)
                {
                        continue;
                }

                error(std::string(type_to_string(type)) + " (p = " + to_string(outlier_probability)
                      + "): " + to_string(distance) + " is not less than " + to_string(max));
        }
}

template <typename T>
void test_line(const std::size_t data_size, const T outlier_probability, std::unordered_map<Type, T>& map, PCG& engine)
{
        const LineData<T> ld = create_line_data<T>(data_size, outlier_probability, engine);

        map[Type::QR_LINE_POINTS] = qr_line<T>(ld.points, ld.f_etalon, ld.stddev);
        map[Type::QR_LINE_OUTLIERS] = qr_line<T>(ld.outliers, ld.f_etalon, ld.stddev);
        map[Type::QR_LINE_MEDIANS] = qr_line<T>(ld.medians, ld.f_etalon, ld.stddev);
        map[Type::QR_LINE_THEIL_SEN] = qr_line<T>(ld.theil_sen, ld.f_etalon, ld.stddev);

        map[Type::THEIL_SEN_POINTS] = theil_sen<T>(ld.points, ld.f_etalon, ld.stddev);
        map[Type::THEIL_SEN_OUTLIERS] = theil_sen<T>(ld.outliers, ld.f_etalon, ld.stddev);
        map[Type::THEIL_SEN_MEDIANS] = theil_sen<T>(ld.medians, ld.f_etalon, ld.stddev);
        map[Type::THEIL_SEN_THEIL_SEN] = theil_sen<T>(ld.theil_sen, ld.f_etalon, ld.stddev);

        map[Type::MEDIANS_POINTS] = medians<T>(ld.points, ld.f_etalon, ld.stddev);
        map[Type::MEDIANS_OUTLIERS] = medians<T>(ld.outliers, ld.f_etalon, ld.stddev);
        map[Type::MEDIANS_MEDIANS] = medians<T>(ld.medians, ld.f_etalon, ld.stddev);
        map[Type::MEDIANS_THEIL_SEN] = medians<T>(ld.theil_sen, ld.f_etalon, ld.stddev);
}

template <typename T>
void test_piecewise(
        const std::size_t data_size,
        const T outlier_probability,
        std::unordered_map<Type, T>& map,
        PCG& engine)
{
        const PiecewiseData<T> pd = create_piecewise_data<T>(data_size, outlier_probability, engine);

        map[Type::QR_PIECEWISE_POINTS] = qr_piecewise<T>(pd.points, pd.f_etalon, pd.breakpoints, pd.stddev);
        map[Type::QR_PIECEWISE_OUTLIERS] = qr_piecewise<T>(pd.outliers, pd.f_etalon, pd.breakpoints, pd.stddev);
        map[Type::QR_PIECEWISE_MEDIANS] = qr_piecewise<T>(pd.medians, pd.f_etalon, pd.breakpoints, pd.stddev);
        map[Type::QR_PIECEWISE_THEIL_SEN] = qr_piecewise<T>(pd.theil_sen, pd.f_etalon, pd.breakpoints, pd.stddev);
}

template <typename T>
std::unordered_map<Type, T> test_all(
        const std::size_t data_size,
        const T outlier_probability,
        const int iteration_count,
        PCG& engine)
{
        std::unordered_map<Type, T> max_distances;

        for (int i = 0; i < iteration_count; ++i)
        {
                std::unordered_map<Type, T> distances;
                test_line<T>(data_size, outlier_probability, distances, engine);
                test_piecewise<T>(data_size, outlier_probability, distances, engine);
                max(distances, max_distances);
        }

        return max_distances;
}

template <typename T>
void test(PCG& engine)
{
        const std::size_t data_size = 600;
        const int iteration_count = 1;

        const std::vector<std::tuple<T, std::unordered_map<Type, T>>> p_limits{
                {0.05,
                 {
                 {Type::QR_LINE_POINTS, 4.2},
                 {Type::QR_LINE_OUTLIERS, 83.8},
                 {Type::QR_LINE_MEDIANS, 4.5},
                 {Type::QR_LINE_THEIL_SEN, 4.3},
                 //
                 {Type::THEIL_SEN_POINTS, 4.9},
                 {Type::THEIL_SEN_OUTLIERS, 6.5},
                 {Type::THEIL_SEN_MEDIANS, 4.9},
                 {Type::THEIL_SEN_THEIL_SEN, 4.8},
                 //
                 {Type::MEDIANS_POINTS, 4.9},
                 {Type::MEDIANS_OUTLIERS, 6.5},
                 {Type::MEDIANS_MEDIANS, 5.1},
                 {Type::MEDIANS_THEIL_SEN, 5.1},
                 //
                 {Type::QR_PIECEWISE_POINTS, 4.8},
                 {Type::QR_PIECEWISE_OUTLIERS, 92.0},
                 {Type::QR_PIECEWISE_MEDIANS, 5.0},
                 {Type::QR_PIECEWISE_THEIL_SEN, 5.0},
                 }},
                { 0.1,
                 {
                 {Type::QR_LINE_POINTS, 4.6},
                 {Type::QR_LINE_OUTLIERS, 145.8},
                 {Type::QR_LINE_MEDIANS, 4.7},
                 {Type::QR_LINE_THEIL_SEN, 4.7},
                 //
                 {Type::THEIL_SEN_POINTS, 6.0},
                 {Type::THEIL_SEN_OUTLIERS, 8.2},
                 {Type::THEIL_SEN_MEDIANS, 6.1},
                 {Type::THEIL_SEN_THEIL_SEN, 6.1},
                 //
                 {Type::MEDIANS_POINTS, 6.6},
                 {Type::MEDIANS_OUTLIERS, 8.5},
                 {Type::MEDIANS_MEDIANS, 6.7},
                 {Type::MEDIANS_THEIL_SEN, 6.7},
                 //
                 {Type::QR_PIECEWISE_POINTS, 5.0},
                 {Type::QR_PIECEWISE_OUTLIERS, 156.0},
                 {Type::QR_PIECEWISE_MEDIANS, 5.1},
                 {Type::QR_PIECEWISE_THEIL_SEN, 5.1},
                 }},
                { 0.2,
                 {
                 {Type::QR_LINE_POINTS, 4.6},
                 {Type::QR_LINE_OUTLIERS, 273.6},
                 {Type::QR_LINE_MEDIANS, 4.8},
                 {Type::QR_LINE_THEIL_SEN, 4.8},
                 //
                 {Type::THEIL_SEN_POINTS, 5.3},
                 {Type::THEIL_SEN_OUTLIERS, 11.4},
                 {Type::THEIL_SEN_MEDIANS, 5.2},
                 {Type::THEIL_SEN_THEIL_SEN, 5.2},
                 //
                 {Type::MEDIANS_POINTS, 5.3},
                 {Type::MEDIANS_OUTLIERS, 11.4},
                 {Type::MEDIANS_MEDIANS, 5.2},
                 {Type::MEDIANS_THEIL_SEN, 5.2},
                 //
                 {Type::QR_PIECEWISE_POINTS, 5.2},
                 {Type::QR_PIECEWISE_OUTLIERS, 274.0},
                 {Type::QR_PIECEWISE_MEDIANS, 5.5},
                 {Type::QR_PIECEWISE_THEIL_SEN, 5.5},
                 }},
                { 0.4,
                 {
                 {Type::QR_LINE_POINTS, 4.3},
                 {Type::QR_LINE_OUTLIERS, 505.4},
                 {Type::QR_LINE_MEDIANS, 7.2},
                 {Type::QR_LINE_THEIL_SEN, 7.3},
                 //
                 {Type::THEIL_SEN_POINTS, 4.9},
                 {Type::THEIL_SEN_OUTLIERS, 24.7},
                 {Type::THEIL_SEN_MEDIANS, 5.0},
                 {Type::THEIL_SEN_THEIL_SEN, 5.0},
                 //
                 {Type::MEDIANS_POINTS, 5.5},
                 {Type::MEDIANS_OUTLIERS, 24.4},
                 {Type::MEDIANS_MEDIANS, 5.8},
                 {Type::MEDIANS_THEIL_SEN, 5.6},
                 //
                 {Type::QR_PIECEWISE_POINTS, 4.8},
                 {Type::QR_PIECEWISE_OUTLIERS, 501.3},
                 {Type::QR_PIECEWISE_MEDIANS, 10.9},
                 {Type::QR_PIECEWISE_THEIL_SEN, 9.9},
                 }},
        };

        for (const auto& [outlier_probability, limits] : p_limits)
        {
                const std::unordered_map<Type, T> max_distances =
                        test_all(data_size, outlier_probability, iteration_count, engine);

                if (std::is_same_v<T, double>)
                {
                        LOG("\n{" + to_string(outlier_probability, 2) + ",");
                        write_distances(max_distances);
                        LOG("}");
                }

                check_distances(outlier_probability, max_distances, limits);
        }
}

void test_median()
{
        LOG("Test linear fit");

        PCG engine;

        test<float>(engine);
        test<double>(engine);
        test<long double>(engine);

        LOG("Test linear fit passed");
}

TEST_SMALL("Linear Fit", test_median)
}
}
