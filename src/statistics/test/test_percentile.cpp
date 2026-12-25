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

#include "compare.h"

#include <src/com/log.h>
#include <src/statistics/percentile.h>
#include <src/test/test.h>

#include <algorithm>
#include <vector>

namespace ns::statistics::test
{
namespace
{
template <typename T>
void test()
{
        {
                std::vector<T> data{5, 2, 4, 1, 3};
                std::vector<T> v = data;

                compare(percentile(&v, T{50}), T{3});
                compare(percentile(&v, T{0}), T{1});
                compare(percentile(&v, T{100}), T{5});
                compare(percentile(&v, T{25}), T{2});
                compare(percentile(&v, T{75}), T{4});
                compare(percentile(&v, T{100} / 8), T{1.5});
                compare(percentile(&v, T{100} / 8 * 5), T{3.5});
                compare(percentile(&v, T{100} / 8 * 3), T{2.5});
                compare(percentile(&v, T{100} / 8 * 7), T{4.5});

                std::ranges::sort(data);
                std::ranges::sort(v);
                compare(v, data);
        }
        {
                std::vector<T> data{5, 2, 4, 3};
                std::vector<T> v = data;

                compare(percentile(&v, T{50}), T{3.5});
                compare(percentile(&v, T{0}), T{2});
                compare(percentile(&v, T{100}), T{5});
                compare(percentile(&v, T{100} / 3), T{3});
                compare(percentile(&v, T{100} / 3 * 2), T{4});
                compare(percentile(&v, T{100} / 6), T{2.5});
                compare(percentile(&v, T{100} / 6 * 5), T{4.5});

                std::ranges::sort(data);
                std::ranges::sort(v);
                compare(v, data);
        }
        {
                std::vector<T> data{2};
                std::vector<T> v = data;

                compare(percentile(&v, T{50}), T{2});
                compare(percentile(&v, T{0}), T{2});
                compare(percentile(&v, T{100}), T{2});
                compare(percentile(&v, T{25}), T{2});
                compare(percentile(&v, T{75}), T{2});

                std::ranges::sort(data);
                std::ranges::sort(v);
                compare(v, data);
        }
        {
                std::vector<T> data{2, 1};
                std::vector<T> v = data;

                compare(percentile(&v, T{50}), T{1.5});
                compare(percentile(&v, T{0}), T{1});
                compare(percentile(&v, T{100}), T{2});
                compare(percentile(&v, T{25}), T{1.25});
                compare(percentile(&v, T{75}), T{1.75});

                std::ranges::sort(data);
                std::ranges::sort(v);
                compare(v, data);
        }
        {
                std::vector<T> data{2, 1, 3};
                std::vector<T> v = data;

                compare(percentile(&v, T{50}), T{2});
                compare(percentile(&v, T{0}), T{1});
                compare(percentile(&v, T{100}), T{3});
                compare(percentile(&v, T{25}), T{1.5});
                compare(percentile(&v, T{75}), T{2.5});

                std::ranges::sort(data);
                std::ranges::sort(v);
                compare(v, data);
        }
}

void test_percentile()
{
        LOG("Test percentile");

        test<float>();
        test<double>();
        test<long double>();

        LOG("Test percentile passed");
}

TEST_SMALL("Percentile", test_percentile)
}
}
