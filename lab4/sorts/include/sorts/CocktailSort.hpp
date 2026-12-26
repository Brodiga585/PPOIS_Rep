#pragma once

#include "Detail.hpp"

#include <functional>
#include <iterator>
#include <type_traits>

namespace sorting
{
template<typename Iterator, typename Compare = std::less<>>
void cocktail_sort(Iterator first, Iterator last, Compare compare = Compare{});

template<typename Container, typename Compare = std::less<>,
         std::enable_if_t<detail::has_begin<Container>::value, int> = 0>
void cocktail_sort(Container& container, Compare compare = Compare{});
}  // namespace sorting

#include "../../src/CocktailSort.tpp"
