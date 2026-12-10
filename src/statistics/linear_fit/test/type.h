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
#include <src/com/log.h>

#include <cmath>
#include <iomanip>
#include <ios>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>

namespace ns::statistics::linear_fit::test
{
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

inline std::string_view type_to_string(const Type type)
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
void write_distances(const std::unordered_map<Type, T>& distances)
{
        std::ostringstream oss;
        oss << std::fixed;
        oss << std::setprecision(2);

        oss << "{\n";

        const auto write = [&](const Type key)
        {
                const auto iter = distances.find(key);
                ASSERT(iter != distances.end());
                oss << "{Type::" << type_to_string(key) << ", " << std::ceil(iter->second * 100) / 100 << "},\n";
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

        oss << '}';

        LOG(oss.str());
}
}
