/*
Copyright (C) 2017-2027 Topological Manifold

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

#include "checks.h"

#include <src/com/error.h>
#include <src/numerical/matrix.h>
#include <src/numerical/vector.h>

#include <cstddef>
#include <tuple>
#include <vector>

namespace ns::filter::core
{
namespace smooth_implementation
{
template <std::size_t N, typename T, template <typename... Ts> typename Container>
void check_size(
        const Container<numerical::Matrix<N, N, T>>& predict_f,
        const Container<numerical::Vector<N, T>>& predict_x,
        const Container<numerical::Matrix<N, N, T>>& predict_p,
        const Container<numerical::Vector<N, T>>& x,
        const Container<numerical::Matrix<N, N, T>>& p)
{
        const std::size_t s = predict_f.size();

        if (!(s == predict_x.size() && s == predict_p.size() && s == x.size() && s == p.size()))
        {
                error("Container sizes are not equal");
        }
}

template <std::size_t N, typename T>
[[nodiscard]] std::tuple<numerical::Vector<N, T>, numerical::Matrix<N, N, T>> smooth(
        const numerical::Matrix<N, N, T>& predict_f_next,
        const numerical::Vector<N, T>& predict_x_next,
        const numerical::Matrix<N, N, T>& predict_p_next,
        const numerical::Vector<N, T>& smooth_x_next,
        const numerical::Matrix<N, N, T>& smooth_p_next,
        const numerical::Vector<N, T>& x,
        const numerical::Matrix<N, N, T>& p)
{
        const numerical::Matrix<N, N, T> k = p * predict_f_next.transposed() * predict_p_next.inversed();

        const auto smooth_x = x + k * (smooth_x_next - predict_x_next);
        const auto smooth_p = p + k * (smooth_p_next - predict_p_next) * k.transposed();
        const auto smooth_p_s = numerical::symmetrize(smooth_p);

        check_x_p("Smooth", smooth_x, smooth_p_s);

        return {smooth_x, smooth_p_s};
}
}

template <std::size_t N, typename T, template <typename... Ts> typename Container>
[[nodiscard]] std::tuple<std::vector<numerical::Vector<N, T>>, std::vector<numerical::Matrix<N, N, T>>> smooth_all(
        const Container<numerical::Matrix<N, N, T>>& predict_f,
        const Container<numerical::Vector<N, T>>& predict_x,
        const Container<numerical::Matrix<N, N, T>>& predict_p,
        const Container<numerical::Vector<N, T>>& x,
        const Container<numerical::Matrix<N, N, T>>& p)
{
        namespace impl = smooth_implementation;

        impl::check_size(predict_f, predict_x, predict_p, x, p);

        if (x.empty())
        {
                return {{}, {}};
        }

        std::vector<numerical::Vector<N, T>> x_s(x.size());
        std::vector<numerical::Matrix<N, N, T>> p_s(p.size());

        x_s.back() = x.back();
        p_s.back() = p.back();

        for (auto i = std::ssize(x) - 2; i >= 0; --i)
        {
                std::tie(x_s[i], p_s[i]) = impl::smooth(
                        predict_f[i + 1], predict_x[i + 1], predict_p[i + 1], x_s[i + 1], p_s[i + 1], x[i], p[i]);
        }

        return {std::move(x_s), std::move(p_s)};
}

template <std::size_t N, typename T, template <typename... Ts> typename Container>
[[nodiscard]] std::tuple<numerical::Vector<N, T>, numerical::Matrix<N, N, T>> smooth_first(
        const Container<numerical::Matrix<N, N, T>>& predict_f,
        const Container<numerical::Vector<N, T>>& predict_x,
        const Container<numerical::Matrix<N, N, T>>& predict_p,
        const Container<numerical::Vector<N, T>>& x,
        const Container<numerical::Matrix<N, N, T>>& p)
{
        namespace impl = smooth_implementation;

        impl::check_size(predict_f, predict_x, predict_p, x, p);

        if (x.empty())
        {
                error("No data for smoothing");
        }

        numerical::Vector<N, T> x_s = x.back();
        numerical::Matrix<N, N, T> p_s = p.back();

        for (auto i = std::ssize(x) - 2; i >= 0; --i)
        {
                std::tie(x_s, p_s) =
                        impl::smooth(predict_f[i + 1], predict_x[i + 1], predict_p[i + 1], x_s, p_s, x[i], p[i]);
        }

        return {x_s, p_s};
}
}
