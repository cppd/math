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

#include <cstddef>
#include <span>
#include <vector>

namespace ns::numerical
{
template <typename T>
class QrMatrix final
{
        const std::size_t rows_;
        const std::size_t columns_;

        std::vector<T> data_;

        [[nodiscard]] std::size_t column_offset(const std::size_t c) const
        {
                ASSERT(c < columns_);
                return c * rows_;
        }

        [[nodiscard]] std::size_t element_offset(const std::size_t r, const std::size_t c) const
        {
                ASSERT(r < rows_);
                return column_offset(c) + r;
        }

public:
        QrMatrix(const std::size_t rows, const std::size_t columns)
                : rows_(rows),
                  columns_(columns),
                  data_(rows * columns)
        {
                if (rows_ == 0)
                {
                        error("Matrix size error, row count = 0");
                }

                if (columns_ == 0)
                {
                        error("Matrix size error, column count = 0");
                }
        }

        [[nodiscard]] std::size_t rows() const
        {
                return rows_;
        }

        [[nodiscard]] std::size_t columns() const
        {
                return columns_;
        }

        [[nodiscard]] std::span<const T> column(const std::size_t c) const
        {
                const auto iter = data_.cbegin() + column_offset(c);
                return {iter, iter + rows_};
        }

        [[nodiscard]] std::span<T> column(const std::size_t c)
        {
                const auto iter = data_.begin() + column_offset(c);
                return {iter, iter + rows_};
        }

        [[nodiscard]] const T& operator[](const std::size_t r, const std::size_t c) const
        {
                return data_[element_offset(r, c)];
        }

        [[nodiscard]] T& operator[](const std::size_t r, const std::size_t c)
        {
                return data_[element_offset(r, c)];
        }
};

template <typename T>
class QrVector final
{
        std::vector<T> data_;

public:
        explicit QrVector(const std::size_t rows)
                : data_(rows)
        {
                if (data_.empty())
                {
                        error("Vector size error, size = 0");
                }
        }

        explicit QrVector(const std::span<const T> data)
                : data_(data.cbegin(), data.cend())
        {
                if (data_.empty())
                {
                        error("Vector size error, size = 0");
                }
        }

        [[nodiscard]] std::size_t size() const
        {
                return data_.size();
        }

        [[nodiscard]] std::span<const T> data() const
        {
                return {data_.cbegin(), data_.cend()};
        }

        [[nodiscard]] std::span<T> data()
        {
                return {data_.begin(), data_.end()};
        }

        [[nodiscard]] const T& operator[](const std::size_t r) const
        {
                ASSERT(r < data_.size());
                return data_[r];
        }

        [[nodiscard]] T& operator[](const std::size_t r)
        {
                ASSERT(r < data_.size());
                return data_[r];
        }
};
}
