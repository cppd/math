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
#include <iomanip>
#include <ios>
#include <sstream>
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

template <typename T>
T compute_percentile(std::vector<T> data, const T percentile)
{
        ASSERT(!data.empty());
        ASSERT(percentile >= 0 && percentile <= 100);

        const T r = (percentile / 100) * (data.size() - 1);
        const std::size_t low = std::floor(r);
        const std::size_t high = std::ceil(r);

        std::nth_element(data.begin(), data.begin() + low, data.end());

        const T low_value = data[low];
        if (low == high)
        {
                return low_value;
        }

        const auto high_value = *std::min_element(data.begin() + low + 1, data.end());
        return std::lerp(low_value, high_value, r - low);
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
std::unordered_map<Type, T> test_line(
        const std::size_t data_size,
        const T outlier_probability,
        const T gate,
        PCG& engine)
{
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
std::unordered_map<Type, T> test_piecewise(
        const std::size_t data_size,
        const T outlier_probability,
        const T gate,
        PCG& engine)
{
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
        const T gate,
        PCG& engine)
{
        std::unordered_map<Type, T> max_distances;

        for (int i = 0; i < iteration_count; ++i)
        {
                max(test_line<T>(data_size, outlier_probability, gate, engine), max_distances);
                max(test_piecewise<T>(data_size, outlier_probability, gate, engine), max_distances);
        }

        return max_distances;
}

template <typename T>
void test(PCG& engine)
{
        const T gate = 3;
        const std::size_t data_size = 200;
        const int iteration_count = 5;

        const std::vector<std::tuple<T, std::unordered_map<Type, T>>> p_limits{
                {0.0,
                 {
                 {Type::QR_LINE_POINTS, 0.34},
                 {Type::QR_LINE_MEDIANS, 0.38},
                 {Type::QR_LINE_THEIL_SEN, 0.38},
                 //
                 {Type::THEIL_SEN_POINTS, 0.36},
                 {Type::THEIL_SEN_MEDIANS, 0.41},
                 {Type::THEIL_SEN_THEIL_SEN, 0.41},
                 //
                 {Type::MEDIANS_POINTS, 0.38},
                 {Type::MEDIANS_MEDIANS, 0.43},
                 {Type::MEDIANS_THEIL_SEN, 0.43},
                 //
                 {Type::QR_PIECEWISE_POINTS, 0.71},
                 {Type::QR_PIECEWISE_MEDIANS, 0.71},
                 {Type::QR_PIECEWISE_THEIL_SEN, 0.70},
                 }},
                {0.2,
                 {
                 {Type::QR_LINE_POINTS, 4.14},
                 {Type::QR_LINE_MEDIANS, 0.47},
                 {Type::QR_LINE_THEIL_SEN, 0.45},
                 //
                 {Type::THEIL_SEN_POINTS, 0.72},
                 {Type::THEIL_SEN_MEDIANS, 0.51},
                 {Type::THEIL_SEN_THEIL_SEN, 0.47},
                 //
                 {Type::MEDIANS_POINTS, 0.72},
                 {Type::MEDIANS_MEDIANS, 0.52},
                 {Type::MEDIANS_THEIL_SEN, 0.52},
                 //
                 {Type::QR_PIECEWISE_POINTS, 3.53},
                 {Type::QR_PIECEWISE_MEDIANS, 0.66},
                 {Type::QR_PIECEWISE_THEIL_SEN, 0.66},
                 }},
                {0.4,
                 {
                 {Type::QR_LINE_POINTS, 7.47},
                 {Type::QR_LINE_MEDIANS, 1.50},
                 {Type::QR_LINE_THEIL_SEN, 1.46},
                 //
                 {Type::THEIL_SEN_POINTS, 1.77},
                 {Type::THEIL_SEN_MEDIANS, 0.75},
                 {Type::THEIL_SEN_THEIL_SEN, 0.77},
                 //
                 {Type::MEDIANS_POINTS, 1.90},
                 {Type::MEDIANS_MEDIANS, 0.75},
                 {Type::MEDIANS_THEIL_SEN, 0.77},
                 //
                 {Type::QR_PIECEWISE_POINTS, 6.58},
                 {Type::QR_PIECEWISE_MEDIANS, 1.34},
                 {Type::QR_PIECEWISE_THEIL_SEN, 1.38},
                 }},
        };

        for (const auto& [outlier_probability, limits] : p_limits)
        {
                const std::unordered_map<Type, T> max_distances =
                        test_all(data_size, outlier_probability, iteration_count, gate, engine);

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
void test_performance_piecewise(
        const int data_size,
        const T outlier_probability,
        const T gate,
        const int iteration_count,
        PCG& engine)
{
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << std::left;

        const auto log_time = [&](const std::string& name, const T time)
        {
                oss << std::setw(14) << (name + " time") << " = " << 1000 * time << "ms" << '\n';
        };

        const auto log_rejection = [&](const std::string& name, const T rejection)
        {
                oss << std::setw(19) << (name + " rejection") << " = " << 100 * rejection << '%' << '\n';
        };

        const auto log_rmse = [&](const Type type, std::vector<T> rmse)
        {
                const T max = *std::ranges::max_element(rmse);

                const T percentile = 99.9;
                const T p = compute_percentile(rmse, percentile);

                oss << std::setw(22) << type_to_string(type);
                oss << " max = " << max << ", p(" << percentile << ") = " << p << '\n';
        };

        T sum_time_medians = 0;
        T sum_time_theil_sen = 0;

        std::vector<T> rmse_points;
        std::vector<T> rmse_medians;
        std::vector<T> rmse_theil_sen;

        T sum_r_medians = 0;
        T sum_r_theil_sen = 0;

        for (int i = 0; i < iteration_count; ++i)
        {
                const PiecewiseData<T> pd = create_piecewise_data<T>(data_size, outlier_probability, engine);

                const Clock::time_point medians_start_time = Clock::now();
                const auto points_medians = linear_fit::filter_points_medians(pd.points, pd.breakpoints, gate);
                sum_time_medians += duration_from(medians_start_time);

                const Clock::time_point theil_sen_start_time = Clock::now();
                const auto points_theil_sen = linear_fit::filter_points_theil_sen(pd.points, pd.breakpoints, gate);
                sum_time_theil_sen += duration_from(theil_sen_start_time);

                rmse_points.push_back(qr_piecewise<T>(pd.points, pd.f_etalon, pd.breakpoints));
                rmse_medians.push_back(qr_piecewise<T>(points_medians, pd.f_etalon, pd.breakpoints));
                rmse_theil_sen.push_back(qr_piecewise<T>(points_theil_sen, pd.f_etalon, pd.breakpoints));

                sum_r_medians += static_cast<T>(pd.points.size() - points_medians.size()) / pd.points.size();
                sum_r_theil_sen += static_cast<T>(pd.points.size() - points_theil_sen.size()) / pd.points.size();
        }

        oss << "Linear Fit Piecewise; Outlier probability = " << 100 * outlier_probability
            << "%; Data size = " << data_size << "; Gate = " << gate << '\n';

        log_rejection("Medians", sum_r_medians / iteration_count);
        log_rejection("Theil-Sen", sum_r_theil_sen / iteration_count);

        log_time("Medians", sum_time_medians / iteration_count);
        log_time("Theil-Sen", sum_time_theil_sen / iteration_count);

        log_rmse(Type::QR_PIECEWISE_POINTS, rmse_points);
        log_rmse(Type::QR_PIECEWISE_MEDIANS, rmse_medians);
        log_rmse(Type::QR_PIECEWISE_THEIL_SEN, rmse_theil_sen);

        LOG(oss.str());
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

        const int iteration_count = 10'000;

        for (int p_10 = 0; p_10 <= 4; ++p_10)
        {
                for (int data_size = 100; data_size <= 1600; data_size *= 2)
                {
                        LOG("\n---------------------------------------------------------------");
                        for (int gate = 2; gate <= 5; ++gate)
                        {
                                LOG("");
                                test_performance_piecewise<double>(
                                        data_size, p_10 / 10.0, gate, iteration_count, engine);
                        }
                }
        }

        LOG("Test linear fit performance passed");
}

TEST_SMALL("Linear Fit", test_linear_fit)
TEST_PERFORMANCE("Linear Fit", test_performance)
}
}
