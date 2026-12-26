#pragma once

#include <algorithm>
#include <iterator>
#include <type_traits>
#include <utility>
#include <vector>

namespace sorting
{
template<typename Iterator, typename Compare>
void strand_sort(Iterator first, Iterator last, Compare compare)
{
    using category = typename std::iterator_traits<Iterator>::iterator_category;
    using value_type = typename std::iterator_traits<Iterator>::value_type;
    static_assert(std::is_base_of_v<std::forward_iterator_tag, category>,
                  "strand_sort requires forward iterators");

    std::vector<value_type> remaining(first, last);
    if (remaining.empty())
    {
        return;
    }

    std::vector<value_type> result;
    result.reserve(remaining.size());

    while (!remaining.empty())
    {
        std::vector<value_type> strand;
        strand.push_back(std::move(remaining.front()));
        remaining.erase(remaining.begin());

        for (auto it = remaining.begin(); it != remaining.end();)
        {
            if (!compare(*it, strand.back()))
            {
                strand.push_back(std::move(*it));
                it = remaining.erase(it);
            }
            else
            {
                ++it;
            }
        }

        std::vector<value_type> merged;
        merged.reserve(result.size() + strand.size());
        auto left_it = result.begin();
        auto right_it = strand.begin();
        while (left_it != result.end() && right_it != strand.end())
        {
            if (compare(*right_it, *left_it))
            {
                merged.push_back(std::move(*right_it));
                ++right_it;
            }
            else
            {
                merged.push_back(std::move(*left_it));
                ++left_it;
            }
        }
        for (; left_it != result.end(); ++left_it)
        {
            merged.push_back(std::move(*left_it));
        }
        for (; right_it != strand.end(); ++right_it)
        {
            merged.push_back(std::move(*right_it));
        }
        result = std::move(merged);
    }

    std::move(result.begin(), result.end(), first);
}

template<typename Container, typename Compare,
         std::enable_if_t<detail::has_begin<Container>::value, int>>
void strand_sort(Container& container, Compare compare)
{
    strand_sort(std::begin(container), std::end(container), std::move(compare));
}
}  // namespace sorting
