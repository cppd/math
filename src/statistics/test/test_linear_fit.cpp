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

#include <src/com/error.h>
#include <src/com/log.h>
#include <src/com/random/pcg.h>
#include <src/numerical/vector_object.h>
#include <src/statistics/linear_fit/linear_filter.h>
#include <src/statistics/linear_fit/linear_fit.h>
#include <src/test/test.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <ios>
#include <random>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace ns::statistics::test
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

template <typename T>
struct LineData final
{
        LineFunction<T> etalon_f;
        T stddev;
        std::vector<numerical::Vector<2, T>> points;
        std::vector<numerical::Vector<2, T>> outliers;
        std::vector<numerical::Vector<2, T>> medians;
        std::vector<numerical::Vector<2, T>> theil_sen;
};

template <typename T>
LineData<T> create_line_data(PCG& engine)
{
        const LineFunction<T> etalon_f(engine);

        const std::size_t data_size = 1'000;

        const T x_min = -100;
        const T x_max = 100;

        const T noise_stddev = 0.1;
        const T stddev = noise_stddev / std::sqrt(data_size);

        const T gate = 4;
        const T outlier_probability = 0.25;
        const T outlier_min = -1;
        const T outlier_max = 10;

        const std::vector<numerical::Vector<2, T>> points =
                line_points(etalon_f, x_min, x_max, noise_stddev, data_size, engine);

        const std::vector<numerical::Vector<2, T>> outliers =
                add_outliers(points, etalon_f, x_min, x_max, outlier_probability, outlier_min, outlier_max, engine);

        const std::vector<numerical::Vector<2, T>> medians = linear_fit::filter_points_medians(outliers, gate);

        const std::vector<numerical::Vector<2, T>> theil_sen = linear_fit::filter_points_theil_sen(outliers, gate);

        return {
                .etalon_f = etalon_f,
                .stddev = stddev,
                .points = points,
                .outliers = outliers,
                .medians = medians,
                .theil_sen = theil_sen,
        };
}

template <typename T>
struct PiecewiseData final
{
        PiecewiseFunction<T> etalon_f;
        T stddev;
        std::vector<T> breakpoints;
        std::vector<numerical::Vector<2, T>> points;
        std::vector<numerical::Vector<2, T>> outliers;
        std::vector<numerical::Vector<2, T>> medians;
        std::vector<numerical::Vector<2, T>> theil_sen;
};

template <typename T>
PiecewiseData<T> create_piecewise_data(PCG& engine)
{
        const std::size_t data_size = 1'000;

        const T x_min = -100;
        const T x_max = 100;

        const T noise_stddev = 0.1;
        const T stddev = noise_stddev / std::sqrt(data_size);

        const std::vector<T> breakpoints{
                -100,
                std::uniform_real_distribution<T>(-51, -49)(engine),
                std::uniform_real_distribution<T>(-1, 1)(engine),
                std::uniform_real_distribution<T>(49, 51)(engine),
        };

        const T gate = 4;
        const T outlier_probability = 0.25;
        const T outlier_min = -1;
        const T outlier_max = 10;

        const PiecewiseFunction<T> etalon_f(breakpoints, engine);

        const std::vector<numerical::Vector<2, T>> points =
                line_points(etalon_f, x_min, x_max, noise_stddev, data_size, engine);

        const std::vector<numerical::Vector<2, T>> outliers =
                add_outliers(points, etalon_f, x_min, x_max, outlier_probability, outlier_min, outlier_max, engine);

        const std::vector<numerical::Vector<2, T>> medians =
                linear_fit::filter_points_medians(outliers, breakpoints, gate);

        const std::vector<numerical::Vector<2, T>> theil_sen =
                linear_fit::filter_points_theil_sen(outliers, breakpoints, gate);

        return {
                .etalon_f = etalon_f,
                .stddev = stddev,
                .breakpoints = breakpoints,
                .points = points,
                .outliers = outliers,
                .medians = medians,
                .theil_sen = theil_sen,
        };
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

template <typename T, typename F>
T compute_distance(const std::vector<numerical::Vector<2, T>>& points, const F& f, const F& etalon_f, const T stddev)
{
        const T rmse = compute_rmse(points, etalon_f, f);
        return rmse / stddev;
}

template <typename T>
T qr_line(const std::vector<numerical::Vector<2, T>>& points, const LineFunction<T>& etalon_f, const T stddev)
{
        const linear_fit::Line line = linear_fit::linear_fit_qr(points);
        const LineFunction f(line);
        return compute_distance(points, f, etalon_f, stddev);
}

template <typename T>
T theil_sen(const std::vector<numerical::Vector<2, T>>& points, const LineFunction<T>& etalon_f, const T stddev)
{
        const linear_fit::Line line = linear_fit::linear_fit_theil_sen(points);
        const LineFunction f(line);
        return compute_distance(points, f, etalon_f, stddev);
}

template <typename T>
T medians(const std::vector<numerical::Vector<2, T>>& points, const LineFunction<T>& etalon_f, const T stddev)
{
        const linear_fit::Line line = linear_fit::linear_fit_medians(points);
        const LineFunction f(line);
        return compute_distance(points, f, etalon_f, stddev);
}

template <typename T>
T qr_piecewise(
        const std::vector<numerical::Vector<2, T>>& points,
        const PiecewiseFunction<T>& etalon_f,
        const std::vector<T>& breakpoints,
        const T stddev)
{
        const std::vector<T> betas_s = linear_fit::linear_fit_qr_piecewise(points, breakpoints);
        const PiecewiseFunction<T> f(breakpoints, betas_s);
        return compute_distance(points, f, etalon_f, stddev);
}

enum class Type
{
        QR_LINE_POINTS,
        QR_LINE_OUTLIERS,
        QR_LINE_MEDIANS,
        QR_LINE_THEIL_SEN,

        QR_PIECEWISE_POINTS,
        QR_PIECEWISE_OUTLIERS,
        QR_PIECEWISE_MEDIANS,
        QR_PIECEWISE_THEIL_SEN,

        THEIL_SEN_POINTS,
        THEIL_SEN_OUTLIERS,
        THEIL_SEN_MEDIANS,
        THEIL_SEN_THEIL_SEN,

        MEDIANS_POINTS,
        MEDIANS_OUTLIERS,
        MEDIANS_MEDIANS,
        MEDIANS_THEIL_SEN,
};

std::string_view type_to_string(const Type type)
{
        switch (type)
        {
        case Type::QR_LINE_POINTS:
                return "QR_LINE_POINTS";
        case Type::QR_LINE_OUTLIERS:
                return "QR_LINE_OUTLIERS";
        case Type::QR_LINE_MEDIANS:
                return "QR_LINE_MEDIANS";
        case Type::QR_LINE_THEIL_SEN:
                return "QR_LINE_THEIL_SEN";

        case Type::QR_PIECEWISE_POINTS:
                return "QR_PIECEWISE_POINTS";
        case Type::QR_PIECEWISE_OUTLIERS:
                return "QR_PIECEWISE_OUTLIERS";
        case Type::QR_PIECEWISE_MEDIANS:
                return "QR_PIECEWISE_MEDIANS";
        case Type::QR_PIECEWISE_THEIL_SEN:
                return "QR_PIECEWISE_THEIL_SEN";

        case Type::THEIL_SEN_POINTS:
                return "THEIL_SEN_POINTS";
        case Type::THEIL_SEN_OUTLIERS:
                return "THEIL_SEN_OUTLIERS";
        case Type::THEIL_SEN_MEDIANS:
                return "THEIL_SEN_MEDIANS";
        case Type::THEIL_SEN_THEIL_SEN:
                return "THEIL_SEN_THEIL_SEN";

        case Type::MEDIANS_POINTS:
                return "MEDIANS_POINTS";
        case Type::MEDIANS_OUTLIERS:
                return "MEDIANS_OUTLIERS";
        case Type::MEDIANS_MEDIANS:
                return "MEDIANS_MEDIANS";
        case Type::MEDIANS_THEIL_SEN:
                return "MEDIANS_THEIL_SEN";
        }
        error("Unknown compute type");
}

template <typename T>
void check(const Type type, const T max_distance, const T distance)
{
        if (distance <= max_distance)
        {
                return;
        }

        error(std::string(type_to_string(type)) + ": " + to_string(distance) + " is not less than "
              + to_string(max_distance));
}

template <typename T>
void write_distances(const std::unordered_map<Type, T>& distances)
{
        std::ostringstream oss;
        oss << std::fixed;
        oss << std::setprecision(1);

        const auto write = [&](const Type key)
        {
                const auto iter = distances.find(key);
                ASSERT(iter != distances.end());
                oss << "{Type::" << type_to_string(key) << ", " << std::ceil(iter->second * 10) / 10 << "},\n";
        };

        const Type t = Type::QR_LINE_POINTS;
        switch (t)
        {
        case Type::QR_LINE_POINTS:
                write(Type::QR_LINE_POINTS);
                [[fallthrough]];
        case Type::QR_LINE_OUTLIERS:
                write(Type::QR_LINE_OUTLIERS);
                [[fallthrough]];
        case Type::QR_LINE_MEDIANS:
                write(Type::QR_LINE_MEDIANS);
                [[fallthrough]];
        case Type::QR_LINE_THEIL_SEN:
                write(Type::QR_LINE_THEIL_SEN);
                oss << "//" << '\n';
                [[fallthrough]];

        case Type::THEIL_SEN_POINTS:
                write(Type::THEIL_SEN_POINTS);
                [[fallthrough]];
        case Type::THEIL_SEN_OUTLIERS:
                write(Type::THEIL_SEN_OUTLIERS);
                [[fallthrough]];
        case Type::THEIL_SEN_MEDIANS:
                write(Type::THEIL_SEN_MEDIANS);
                [[fallthrough]];
        case Type::THEIL_SEN_THEIL_SEN:
                write(Type::THEIL_SEN_THEIL_SEN);
                oss << "//" << '\n';
                [[fallthrough]];

        case Type::MEDIANS_POINTS:
                write(Type::MEDIANS_POINTS);
                [[fallthrough]];
        case Type::MEDIANS_OUTLIERS:
                write(Type::MEDIANS_OUTLIERS);
                [[fallthrough]];
        case Type::MEDIANS_MEDIANS:
                write(Type::MEDIANS_MEDIANS);
                [[fallthrough]];
        case Type::MEDIANS_THEIL_SEN:
                write(Type::MEDIANS_THEIL_SEN);
                oss << "//" << '\n';
                [[fallthrough]];

        case Type::QR_PIECEWISE_POINTS:
                write(Type::QR_PIECEWISE_POINTS);
                [[fallthrough]];
        case Type::QR_PIECEWISE_OUTLIERS:
                write(Type::QR_PIECEWISE_OUTLIERS);
                [[fallthrough]];
        case Type::QR_PIECEWISE_MEDIANS:
                write(Type::QR_PIECEWISE_MEDIANS);
                [[fallthrough]];
        case Type::QR_PIECEWISE_THEIL_SEN:
                write(Type::QR_PIECEWISE_THEIL_SEN);
        }

        LOG(oss.str());
}

template <typename T>
void test_line(std::unordered_map<Type, T>& map, PCG& engine)
{
        const LineData<T> ld = create_line_data<T>(engine);

        map[Type::QR_LINE_POINTS] = qr_line<T>(ld.points, ld.etalon_f, ld.stddev);
        map[Type::QR_LINE_OUTLIERS] = qr_line<T>(ld.outliers, ld.etalon_f, ld.stddev);
        map[Type::QR_LINE_MEDIANS] = qr_line<T>(ld.medians, ld.etalon_f, ld.stddev);
        map[Type::QR_LINE_THEIL_SEN] = qr_line<T>(ld.theil_sen, ld.etalon_f, ld.stddev);

        map[Type::THEIL_SEN_POINTS] = theil_sen<T>(ld.points, ld.etalon_f, ld.stddev);
        map[Type::THEIL_SEN_OUTLIERS] = theil_sen<T>(ld.outliers, ld.etalon_f, ld.stddev);
        map[Type::THEIL_SEN_MEDIANS] = theil_sen<T>(ld.medians, ld.etalon_f, ld.stddev);
        map[Type::THEIL_SEN_THEIL_SEN] = theil_sen<T>(ld.theil_sen, ld.etalon_f, ld.stddev);

        map[Type::MEDIANS_POINTS] = medians<T>(ld.points, ld.etalon_f, ld.stddev);
        map[Type::MEDIANS_OUTLIERS] = medians<T>(ld.outliers, ld.etalon_f, ld.stddev);
        map[Type::MEDIANS_MEDIANS] = medians<T>(ld.medians, ld.etalon_f, ld.stddev);
        map[Type::MEDIANS_THEIL_SEN] = medians<T>(ld.theil_sen, ld.etalon_f, ld.stddev);
}

template <typename T>
void test_piecewise(std::unordered_map<Type, T>& map, PCG& engine)
{
        const PiecewiseData<T> pd = create_piecewise_data<T>(engine);

        map[Type::QR_PIECEWISE_POINTS] = qr_piecewise<T>(pd.points, pd.etalon_f, pd.breakpoints, pd.stddev);
        map[Type::QR_PIECEWISE_OUTLIERS] = qr_piecewise<T>(pd.outliers, pd.etalon_f, pd.breakpoints, pd.stddev);
        map[Type::QR_PIECEWISE_MEDIANS] = qr_piecewise<T>(pd.medians, pd.etalon_f, pd.breakpoints, pd.stddev);
        map[Type::QR_PIECEWISE_THEIL_SEN] = qr_piecewise<T>(pd.theil_sen, pd.etalon_f, pd.breakpoints, pd.stddev);
}

template <typename T>
void test(PCG& engine)
{
        const std::unordered_map<Type, T> limits{
                {        Type::QR_LINE_POINTS,   4.1},
                {      Type::QR_LINE_OUTLIERS, 404.2},
                {       Type::QR_LINE_MEDIANS,   4.3},
                {     Type::QR_LINE_THEIL_SEN,   4.3},
                //
                {      Type::THEIL_SEN_POINTS,   4.7},
                {    Type::THEIL_SEN_OUTLIERS,  15.5},
                {     Type::THEIL_SEN_MEDIANS,   4.6},
                {   Type::THEIL_SEN_THEIL_SEN,   4.6},
                //
                {        Type::MEDIANS_POINTS,   5.0},
                {      Type::MEDIANS_OUTLIERS,  15.5},
                {       Type::MEDIANS_MEDIANS,   5.0},
                {     Type::MEDIANS_THEIL_SEN,   5.0},
                //
                {   Type::QR_PIECEWISE_POINTS,   5.3},
                { Type::QR_PIECEWISE_OUTLIERS, 405.7},
                {  Type::QR_PIECEWISE_MEDIANS,   5.7},
                {Type::QR_PIECEWISE_THEIL_SEN,   5.7},
        };

        std::unordered_map<Type, T> max_distances;

        for (int i = 0; i < 1; ++i)
        {
                std::unordered_map<Type, T> distances;
                test_line<T>(distances, engine);
                test_piecewise<T>(distances, engine);
                max(distances, max_distances);
        }

        write_distances(max_distances);

        for (const auto& [type, max] : limits)
        {
                const auto iter = max_distances.find(type);
                ASSERT(iter != max_distances.cend());
                check(type, max, iter->second);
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
