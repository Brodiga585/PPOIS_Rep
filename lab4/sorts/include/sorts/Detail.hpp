#pragma once

#include <iterator>
#include <type_traits>
#include <utility>

namespace sorting
{
namespace detail
{
template<typename Container, typename = void>
struct has_begin : std::false_type
{
};

template<typename Container>
struct has_begin<Container,
                 std::void_t<decltype(std::begin(std::declval<Container&>())),
                             decltype(std::end(std::declval<Container&>()))>>
    : std::true_type
{
};
}  // namespace detail
}  // namespace sorting
