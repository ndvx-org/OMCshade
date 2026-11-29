#ifndef FLATTEN_HPP
#define FLATTEN_HPP

#include <cstddef>

#include <array>

template <typename T, std::size_t N, std::size_t M>
constexpr auto flatten_2d(const T (&in)[N][M])
{
    std::array<T, N * M> out{};
    std::size_t k = 0;
    for (auto& row : in)
        for (auto& v : row)
            out[k++] = v;
    return out;
}

#endif