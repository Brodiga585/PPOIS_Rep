#pragma once

#include <algorithm>
#include <iterator>
#include <type_traits>
#include <utility>

namespace sorting
{
template<typename Iterator, typename Compare>
void cocktail_sort(Iterator first, Iterator last, Compare compare)
{
    using category = typename std::iterator_traits<Iterator>::iterator_category;
    static_assert(std::is_base_of_v<std::bidirectional_iterator_tag, category>,
                  "cocktail_sort requires bidirectional iterators");

    if (first == last)
    {
        return;
    }

    auto left = first;
    auto right = std::prev(last);

    while (left != right)
    {
        bool swapped = false;
        auto current = left;
        while (current != right)
        {
            auto next = current;
            ++next;
            if (compare(*next, *current))
            {
                std::iter_swap(current, next);
                swapped = true;
            }
            current = next;
        }
        if (!swapped)
        {
            break;
        }

        --right;
        if (left == right)
        {
            break;
        }

        swapped = false;
        current = right;
        while (current != left)
        {
            auto previous = current;
            --previous;
            if (compare(*current, *previous))
            {
                std::iter_swap(previous, current);
                swapped = true;
            }
            current = previous;
        }
        if (!swapped)
        {
            break;
        }

        ++left;
    }
}

template<typename Container, typename Compare,
         std::enable_if_t<detail::has_begin<Container>::value, int>>
void cocktail_sort(Container& container, Compare compare)
{
    cocktail_sort(std::begin(container), std::end(container), std::move(compare));
}
}  // namespace sorting
