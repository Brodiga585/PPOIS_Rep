#include "model/Student.hpp"
#include "sorts/CocktailSort.hpp"
#include "sorts/StrandSort.hpp"

#include <functional>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace
{
template<typename Range>
void printRange(const std::string& label, const Range& range)
{
    std::cout << label << ": [";
    bool first = true;
    for (const auto& value : range)
    {
        if (!first)
        {
            std::cout << ", ";
        }
        first = false;
        std::cout << value;
    }
    std::cout << "]\n";
}

void printMenu()
{
    std::cout << "\n=== Lab 4. Variant 2: Cocktail sort and Strand sort ===\n"
              << "1. Cocktail sort - array of ints\n"
              << "2. Cocktail sort - vector of strings\n"
              << "3. Cocktail sort - array of Student (default order)\n"
              << "4. Cocktail sort - vector of Student (by name)\n"
              << "5. Strand sort - vector of ints\n"
              << "6. Strand sort - array of strings\n"
              << "7. Strand sort - array of Student (default order)\n"
              << "8. Strand sort - vector of Student (by name)\n"
              << "9. Compare both algorithms on the same numbers\n"
              << "0. Exit\n";
}

void demoCocktailInts()
{
    int values[] = {5, 1, 4, 2, 8, 0, 3, 7, 6, 9};
    printRange("Before", values);
    sorting::cocktail_sort(values);
    printRange("After cocktail sort", values);
}

void demoCocktailStrings()
{
    std::vector<std::string> words{"pear", "apple", "orange", "banana", "kiwi"};
    printRange("Before", words);
    sorting::cocktail_sort(words);
    printRange("After cocktail sort", words);
}

void demoCocktailStudentsDefault()
{
    Student students[] = {Student("Cara", 22), Student("Alice", 20),
                          Student("Bob", 18), Student("Dan", 18)};
    printRange("Before", students);
    sorting::cocktail_sort(students);
    printRange("After cocktail sort", students);
}

void demoCocktailStudentsByName()
{
    std::vector<Student> students{Student("Cara", 22), Student("Alice", 20),
                                  Student("Dan", 18), Student("Bob", 18)};
    printRange("Before", students);
    sorting::cocktail_sort(students, [](const Student& a, const Student& b) {
        return a.name() < b.name();
    });
    printRange("After cocktail sort (by name)", students);
}

void demoStrandInts()
{
    std::vector<int> values{9, 3, 7, 1, 8, 2, 5, 4, 6, 0};
    printRange("Before", values);
    sorting::strand_sort(values);
    printRange("After strand sort", values);
}

void demoStrandStrings()
{
    std::string words[] = {"pear", "apple", "orange", "banana", "kiwi"};
    printRange("Before", words);
    sorting::strand_sort(words);
    printRange("After strand sort", words);
}

void demoStrandStudentsDefault()
{
    Student students[] = {Student("Cara", 22), Student("Alice", 20),
                          Student("Bob", 18), Student("Dan", 18)};
    printRange("Before", students);
    sorting::strand_sort(students);
    printRange("After strand sort", students);
}

void demoStrandStudentsByName()
{
    std::vector<Student> students{Student("Cara", 22), Student("Alice", 20),
                                  Student("Dan", 18), Student("Bob", 18)};
    printRange("Before", students);
    sorting::strand_sort(students, [](const Student& a, const Student& b) {
        return a.name() < b.name();
    });
    printRange("After strand sort (by name)", students);
}

void demoCompareAlgorithms()
{
    const std::vector<int> source{42, 7, -3, 18, 7, 0, 99, 15, 4};
    std::vector<int> first = source;
    std::vector<int> second = source;

    printRange("Before", source);
    sorting::cocktail_sort(first);
    sorting::strand_sort(second);
    printRange("Cocktail sort result", first);
    printRange("Strand sort result", second);
    std::cout << "Results are equal: " << (first == second ? "yes" : "no") << '\n';
}
}  // namespace

int main()
{
    bool running = true;
    while (running)
    {
        printMenu();
        std::cout << "Choose an option: " << std::flush;

        int choice = 0;
        if (!(std::cin >> choice))
        {
            if (std::cin.eof())
            {
                break;
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input, please enter a number.\n";
            continue;
        }

        switch (choice)
        {
        case 1:
            demoCocktailInts();
            break;
        case 2:
            demoCocktailStrings();
            break;
        case 3:
            demoCocktailStudentsDefault();
            break;
        case 4:
            demoCocktailStudentsByName();
            break;
        case 5:
            demoStrandInts();
            break;
        case 6:
            demoStrandStrings();
            break;
        case 7:
            demoStrandStudentsDefault();
            break;
        case 8:
            demoStrandStudentsByName();
            break;
        case 9:
            demoCompareAlgorithms();
            break;
        case 0:
            running = false;
            break;
        default:
            std::cout << "Unknown option.\n";
            break;
        }
    }
    return 0;
}
