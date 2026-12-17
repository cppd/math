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

#include <src/com/chrono.h>
#include <src/com/error.h>
#include <src/com/log.h>
#include <src/com/print.h>
#include <src/com/random/pcg.h>
#include <src/numerical/vector_object.h>
#include <src/progress/progress.h>
#include <src/statistics/linear_fit/linear_filter.h>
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

template <typename T>
T qr_line(const std::vector<numerical::Vector<2, T>>& points, const LineFunction<T>& f_etalon)
{
        const linear_fit::Line line = linear_fit::linear_fit_qr(points);
        const LineFunction f(line);
        return compute_rmse(points, f, f_etalon);
}

template <typename T>
T theil_sen(const std::vector<numerical::Vector<2, T>>& points, const LineFunction<T>& f_etalon)
{
        const linear_fit::Line line = linear_fit::linear_fit_theil_sen(points);
        const LineFunction f(line);
        return compute_rmse(points, f, f_etalon);
}

template <typename T>
T medians(const std::vector<numerical::Vector<2, T>>& points, const LineFunction<T>& f_etalon)
{
        const linear_fit::Line line = linear_fit::linear_fit_medians(points);
        const LineFunction f(line);
        return compute_rmse(points, f, f_etalon);
}

template <typename T>
T qr_piecewise(
        const std::vector<numerical::Vector<2, T>>& points,
        const PiecewiseFunction<T>& f_etalon,
        const std::vector<T>& breakpoints)
{
        const std::vector<T> betas_s = linear_fit::linear_fit_qr_piecewise(points, breakpoints);
        const PiecewiseFunction<T> f(breakpoints, betas_s);
        return compute_rmse(points, f, f_etalon);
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
std::unordered_map<Type, T> test_line(const std::size_t data_size, const T outlier_probability, PCG& engine)
{
        const T gate = 4;

        const LineData<T> ld = create_line_data<T>(data_size, outlier_probability, engine);

        const std::vector<numerical::Vector<2, T>> f_medians = linear_fit::filter_points_medians(ld.points, gate);
        const std::vector<numerical::Vector<2, T>> f_theil_sen = linear_fit::filter_points_theil_sen(ld.points, gate);

        std::unordered_map<Type, T> res;

        res[Type::QR_LINE_POINTS] = qr_line<T>(ld.points, ld.f_etalon);
        res[Type::QR_LINE_MEDIANS] = qr_line<T>(f_medians, ld.f_etalon);
        res[Type::QR_LINE_THEIL_SEN] = qr_line<T>(f_theil_sen, ld.f_etalon);

        res[Type::THEIL_SEN_POINTS] = theil_sen<T>(ld.points, ld.f_etalon);
        res[Type::THEIL_SEN_MEDIANS] = theil_sen<T>(f_medians, ld.f_etalon);
        res[Type::THEIL_SEN_THEIL_SEN] = theil_sen<T>(f_theil_sen, ld.f_etalon);

        res[Type::MEDIANS_POINTS] = medians<T>(ld.points, ld.f_etalon);
        res[Type::MEDIANS_MEDIANS] = medians<T>(f_medians, ld.f_etalon);
        res[Type::MEDIANS_THEIL_SEN] = medians<T>(f_theil_sen, ld.f_etalon);

        return res;
}

template <typename T>
std::unordered_map<Type, T> test_piecewise(const std::size_t data_size, const T outlier_probability, PCG& engine)
{
        const T gate = 4;

        const PiecewiseData<T> pd = create_piecewise_data<T>(data_size, outlier_probability, engine);

        const std::vector<numerical::Vector<2, T>> f_medians =
                linear_fit::filter_points_medians(pd.points, pd.breakpoints, gate);

        const std::vector<numerical::Vector<2, T>> f_theil_sen =
                linear_fit::filter_points_theil_sen(pd.points, pd.breakpoints, gate);

        std::unordered_map<Type, T> res;

        res[Type::QR_PIECEWISE_POINTS] = qr_piecewise<T>(pd.points, pd.f_etalon, pd.breakpoints);
        res[Type::QR_PIECEWISE_MEDIANS] = qr_piecewise<T>(f_medians, pd.f_etalon, pd.breakpoints);
        res[Type::QR_PIECEWISE_THEIL_SEN] = qr_piecewise<T>(f_theil_sen, pd.f_etalon, pd.breakpoints);

        return res;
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
                max(test_line<T>(data_size, outlier_probability, engine), max_distances);
                max(test_piecewise<T>(data_size, outlier_probability, engine), max_distances);
        }

        return max_distances;
}

template <typename T>
void test(PCG& engine)
{
        const std::size_t data_size = 200;
        const int iteration_count = 5;

        const std::vector<std::tuple<T, std::unordered_map<Type, T>>> p_limits{
                {0.0,
                 {
                 {Type::QR_LINE_POINTS, 0.31},
                 {Type::QR_LINE_MEDIANS, 0.31},
                 {Type::QR_LINE_THEIL_SEN, 0.31},
                 //
                 {Type::THEIL_SEN_POINTS, 0.35},
                 {Type::THEIL_SEN_MEDIANS, 0.39},
                 {Type::THEIL_SEN_THEIL_SEN, 0.39},
                 //
                 {Type::MEDIANS_POINTS, 0.36},
                 {Type::MEDIANS_MEDIANS, 0.38},
                 {Type::MEDIANS_THEIL_SEN, 0.38},
                 //
                 {Type::QR_PIECEWISE_POINTS, 0.69},
                 {Type::QR_PIECEWISE_MEDIANS, 0.69},
                 {Type::QR_PIECEWISE_THEIL_SEN, 0.69},
                 }},
                {0.2,
                 {
                 {Type::QR_LINE_POINTS, 8.45},
                 {Type::QR_LINE_MEDIANS, 0.40},
                 {Type::QR_LINE_THEIL_SEN, 0.40},
                 //
                 {Type::THEIL_SEN_POINTS, 0.75},
                 {Type::THEIL_SEN_MEDIANS, 0.48},
                 {Type::THEIL_SEN_THEIL_SEN, 0.48},
                 //
                 {Type::MEDIANS_POINTS, 0.77},
                 {Type::MEDIANS_MEDIANS, 0.48},
                 {Type::MEDIANS_THEIL_SEN, 0.48},
                 //
                 {Type::QR_PIECEWISE_POINTS, 6.62},
                 {Type::QR_PIECEWISE_MEDIANS, 0.70},
                 {Type::QR_PIECEWISE_THEIL_SEN, 0.70},
                 }},
                {0.4,
                 {
                 {Type::QR_LINE_POINTS, 13.28},
                 {Type::QR_LINE_MEDIANS, 2.61},
                 {Type::QR_LINE_THEIL_SEN, 1.93},
                 //
                 {Type::THEIL_SEN_POINTS, 2.24},
                 {Type::THEIL_SEN_MEDIANS, 0.66},
                 {Type::THEIL_SEN_THEIL_SEN, 0.62},
                 //
                 {Type::MEDIANS_POINTS, 2.79},
                 {Type::MEDIANS_MEDIANS, 0.71},
                 {Type::MEDIANS_THEIL_SEN, 0.59},
                 //
                 {Type::QR_PIECEWISE_POINTS, 11.15},
                 {Type::QR_PIECEWISE_MEDIANS, 1.98},
                 {Type::QR_PIECEWISE_THEIL_SEN, 1.30},
                 }},
        };

        for (const auto& [outlier_probability, limits] : p_limits)
        {
                const std::unordered_map<Type, T> max_distances =
                        test_all(data_size, outlier_probability, iteration_count, engine);

                if (std::is_same_v<T, double>)
                {
                        LOG("{" + to_string(outlier_probability, 2) + ",");
                        write_distances(max_distances);
                        LOG("},");
                }

                check_distances(outlier_probability, max_distances, limits);
        }
}

template <typename T>
void test_performance_piecewise(const int data_size, const T outlier_probability, PCG& engine)
{
        const T gate = 4;

        std::unordered_map<Type, T> max_distances;

        const auto log = [&](const Type type)
        {
                LOG(std::string(type_to_string(type)) + " = " + to_string(max_distances[type], 2));
        };

        const int count = 1'000;
        T sum_medians = 0;
        T sum_theil_sen = 0;

        for (int i = 0; i < count; ++i)
        {
                const PiecewiseData<T> pd = create_piecewise_data<T>(data_size, outlier_probability, engine);

                const Clock::time_point medians_start_time = Clock::now();
                const std::vector<numerical::Vector<2, T>> medians_points =
                        linear_fit::filter_points_medians(pd.points, pd.breakpoints, gate);
                sum_medians += duration_from(medians_start_time);

                const Clock::time_point theil_sen_start_time = Clock::now();
                const std::vector<numerical::Vector<2, T>> theil_sen_points =
                        linear_fit::filter_points_theil_sen(pd.points, pd.breakpoints, gate);
                sum_theil_sen += duration_from(theil_sen_start_time);

                std::unordered_map<Type, T> res;

                res[Type::QR_PIECEWISE_POINTS] = qr_piecewise<T>(pd.points, pd.f_etalon, pd.breakpoints);
                res[Type::QR_PIECEWISE_MEDIANS] = qr_piecewise<T>(medians_points, pd.f_etalon, pd.breakpoints);
                res[Type::QR_PIECEWISE_THEIL_SEN] = qr_piecewise<T>(theil_sen_points, pd.f_etalon, pd.breakpoints);

                max(res, max_distances);
        }

        LOG("\nLinear Fit Piecewise; Probability = " + to_string(outlier_probability, 2)
            + "; Data size = " + to_string(data_size));

        LOG("Medians = " + to_string_digit_groups(std::llround(1000 * sum_medians / count)) + "ms");
        LOG("Theil-Sen = " + to_string_digit_groups(std::llround(1000 * sum_theil_sen / count)) + "ms");

        log(Type::QR_PIECEWISE_POINTS);
        log(Type::QR_PIECEWISE_MEDIANS);
        log(Type::QR_PIECEWISE_THEIL_SEN);
}

void test_linear_fit()
{
        LOG("Test linear fit");

        PCG engine;

        test<float>(engine);
        test<double>(engine);
        test<long double>(engine);

        LOG("Test linear fit passed");
}

void test_performance(progress::Ratio* const /*progress*/)
{
        LOG("Test linear fit performance");

        PCG engine;

        for (int data_size = 50; data_size <= 1600; data_size *= 2)
        {
                for (int p = 0; p <= 4; ++p)
                {
                        const double outlier_probability = p / 10.0;
                        test_performance_piecewise<double>(data_size, outlier_probability, engine);
                }
        }

        LOG("Test linear fit performance passed");
}

TEST_SMALL("Linear Fit", test_linear_fit)
TEST_PERFORMANCE("Linear Fit", test_performance)
}
}
