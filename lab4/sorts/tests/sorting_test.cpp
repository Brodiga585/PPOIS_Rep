#include "test_framework.hpp"

#include "model/Student.hpp"
#include "sorts/CocktailSort.hpp"
#include "sorts/StrandSort.hpp"

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

namespace
{
template<typename Container>
bool isSortedAscending(const Container& values)
{
    return std::is_sorted(std::begin(values), std::end(values));
}

template<typename Container>
bool isSortedDescending(const Container& values)
{
    return std::is_sorted(std::begin(values), std::end(values), std::greater<>());
}
}  // namespace

TEST_CASE(cocktail_sort_empty_and_single_element)
{
    std::vector<int> empty;
    sorting::cocktail_sort(empty);
    CHECK(empty.empty());

    std::vector<int> single{42};
    sorting::cocktail_sort(single);
    CHECK(single.size() == 1);
    CHECK(single[0] == 42);
}

TEST_CASE(cocktail_sort_int_array)
{
    int values[] = {5, 1, 4, 2, 3};
    sorting::cocktail_sort(values);
    CHECK(isSortedAscending(values));
    CHECK(values[0] == 1);
    CHECK(values[4] == 5);
}

TEST_CASE(cocktail_sort_int_vector_cases)
{
    std::vector<int> sorted{1, 2, 3, 4};
    sorting::cocktail_sort(sorted);
    CHECK(sorted == std::vector<int>({1, 2, 3, 4}));

    std::vector<int> reversed{5, 4, 3, 2, 1};
    sorting::cocktail_sort(reversed);
    CHECK(reversed == std::vector<int>({1, 2, 3, 4, 5}));

    std::vector<int> duplicates{3, 1, 2, 1, 3, 2};
    sorting::cocktail_sort(duplicates);
    CHECK(duplicates == std::vector<int>({1, 1, 2, 2, 3, 3}));

    std::vector<int> nearlySorted{2, 1, 3};
    sorting::cocktail_sort(nearlySorted);
    CHECK(nearlySorted == std::vector<int>({1, 2, 3}));
}

TEST_CASE(cocktail_sort_custom_comparator)
{
    std::vector<int> values{1, 5, 2, 4, 3};
    sorting::cocktail_sort(values, std::greater<int>());
    CHECK(isSortedDescending(values));
    CHECK(values == std::vector<int>({5, 4, 3, 2, 1}));

    int array[] = {2, 9, 4};
    sorting::cocktail_sort(array, std::greater<int>());
    CHECK(array[0] == 9);
    CHECK(array[2] == 2);
}

TEST_CASE(cocktail_sort_iterator_range)
{
    std::vector<int> values{4, 1, 3, 2};
    sorting::cocktail_sort(values.begin(), values.end());
    CHECK(values == std::vector<int>({1, 2, 3, 4}));

    std::vector<int> descending{1, 3, 2};
    sorting::cocktail_sort(descending.begin(), descending.end(), std::greater<int>());
    CHECK(descending == std::vector<int>({3, 2, 1}));
}

TEST_CASE(cocktail_sort_strings)
{
    std::vector<std::string> words{"pear", "apple", "orange", "banana"};
    sorting::cocktail_sort(words);
    CHECK(isSortedAscending(words));
    CHECK(words.front() == "apple");
    CHECK(words.back() == "pear");
}

TEST_CASE(cocktail_sort_students_default_order)
{
    Student students[] = {Student("Cara", 22), Student("Alice", 20),
                          Student("Bob", 18), Student("Dan", 18)};
    sorting::cocktail_sort(students);

    CHECK(students[0].name() == "Bob");
    CHECK(students[1].name() == "Dan");
    CHECK(students[2].name() == "Alice");
    CHECK(students[3].name() == "Cara");
}

TEST_CASE(cocktail_sort_students_by_name)
{
    std::vector<Student> students{Student("Cara", 22), Student("Alice", 20),
                                  Student("Dan", 18), Student("Bob", 18)};
    sorting::cocktail_sort(students, [](const Student& a, const Student& b) {
        return a.name() < b.name();
    });

    CHECK(students[0].name() == "Alice");
    CHECK(students[1].name() == "Bob");
    CHECK(students[2].name() == "Cara");
    CHECK(students[3].name() == "Dan");
}

TEST_CASE(strand_sort_empty_and_single_element)
{
    std::vector<int> empty;
    sorting::strand_sort(empty);
    CHECK(empty.empty());

    std::vector<int> single{42};
    sorting::strand_sort(single);
    CHECK(single.size() == 1);
    CHECK(single[0] == 42);
}

TEST_CASE(strand_sort_int_array)
{
    int values[] = {5, 1, 4, 2, 3};
    sorting::strand_sort(values);
    CHECK(isSortedAscending(values));
    CHECK(values[0] == 1);
    CHECK(values[4] == 5);
}

TEST_CASE(strand_sort_int_vector_cases)
{
    std::vector<int> sorted{1, 2, 3, 4};
    sorting::strand_sort(sorted);
    CHECK(sorted == std::vector<int>({1, 2, 3, 4}));

    std::vector<int> reversed{5, 4, 3, 2, 1};
    sorting::strand_sort(reversed);
    CHECK(reversed == std::vector<int>({1, 2, 3, 4, 5}));

    std::vector<int> duplicates{3, 1, 2, 1, 3, 2};
    sorting::strand_sort(duplicates);
    CHECK(duplicates == std::vector<int>({1, 1, 2, 2, 3, 3}));
}

TEST_CASE(strand_sort_custom_comparator)
{
    std::vector<int> values{1, 5, 2, 4, 3};
    sorting::strand_sort(values, std::greater<int>());
    CHECK(isSortedDescending(values));
    CHECK(values == std::vector<int>({5, 4, 3, 2, 1}));
}

TEST_CASE(strand_sort_iterator_range)
{
    std::vector<int> values{4, 1, 3, 2};
    sorting::strand_sort(values.begin(), values.end());
    CHECK(values == std::vector<int>({1, 2, 3, 4}));

    std::vector<int> descending{1, 3, 2};
    sorting::strand_sort(descending.begin(), descending.end(), std::greater<int>());
    CHECK(descending == std::vector<int>({3, 2, 1}));
}

TEST_CASE(strand_sort_strings)
{
    std::string words[] = {"pear", "apple", "orange", "banana"};
    sorting::strand_sort(words);
    CHECK(isSortedAscending(words));
    CHECK(words[0] == "apple");
    CHECK(words[3] == "pear");
}

TEST_CASE(strand_sort_students_default_order)
{
    Student students[] = {Student("Cara", 22), Student("Alice", 20),
                          Student("Bob", 18), Student("Dan", 18)};
    sorting::strand_sort(students);

    CHECK(students[0].name() == "Bob");
    CHECK(students[1].name() == "Dan");
    CHECK(students[2].name() == "Alice");
    CHECK(students[3].name() == "Cara");
}

TEST_CASE(strand_sort_students_by_name)
{
    std::vector<Student> students{Student("Cara", 22), Student("Alice", 20),
                                  Student("Dan", 18), Student("Bob", 18)};
    sorting::strand_sort(students, [](const Student& a, const Student& b) {
        return a.name() < b.name();
    });

    CHECK(students[0].name() == "Alice");
    CHECK(students[1].name() == "Bob");
    CHECK(students[2].name() == "Cara");
    CHECK(students[3].name() == "Dan");
}

TEST_CASE(cocktail_and_strand_sort_are_stable)
{
    auto byAge = [](const Student& a, const Student& b) { return a.age() < b.age(); };

    std::vector<Student> cocktail{Student("Second", 18), Student("Alice", 20),
                                  Student("First", 18), Student("Cara", 22)};
    sorting::cocktail_sort(cocktail, byAge);
    CHECK(cocktail[0].name() == "Second");
    CHECK(cocktail[1].name() == "First");
    CHECK(cocktail[2].name() == "Alice");
    CHECK(cocktail[3].name() == "Cara");

    std::vector<Student> strand{Student("Second", 18), Student("Alice", 20),
                                Student("First", 18), Student("Cara", 22)};
    sorting::strand_sort(strand, byAge);
    CHECK(strand[0].name() == "Second");
    CHECK(strand[1].name() == "First");
    CHECK(strand[2].name() == "Alice");
    CHECK(strand[3].name() == "Cara");
}
