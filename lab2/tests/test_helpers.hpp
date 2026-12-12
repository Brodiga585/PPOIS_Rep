#ifndef PIZZERIA_TEST_HELPERS_HPP
#define PIZZERIA_TEST_HELPERS_HPP

#include "catalog/Drink.hpp"
#include "catalog/Ingredient.hpp"
#include "core/Address.hpp"
#include "core/Money.hpp"

#include <memory>
#include <string>
#include <vector>

namespace test_helpers {

inline Address address(const std::string& city = "Moscow",
                       const std::string& street = "Tverskaya",
                       const std::string& building = "1",
                       const std::string& apartment = "",
                       const std::string& postalCode = "101000",
                       double latitude = 55.7558,
                       double longitude = 37.6173) {
    return Address(city, street, building, apartment, postalCode, latitude, longitude);
}

inline Ingredient ingredient(const std::string& name = "Flour",
                             Ingredient::Unit unit = Ingredient::Unit::Gram,
                             double cost = 0.1,
                             double calories = 10.0,
                             std::vector<std::string> allergens = {},
                             bool vegetarian = true) {
    return Ingredient(name, unit, Money::fromRubles(cost), calories,
                      std::move(allergens), vegetarian);
}

inline std::unique_ptr<Drink> drink(const std::string& name = "Cola",
                                    double price = 100.0,
                                    bool available = true,
                                    bool alcoholic = false) {
    return std::make_unique<Drink>(name, "Test drink", Money::fromRubles(price),
                                   500, "TestBrand", alcoholic, 42.0, available);
}

}  // namespace test_helpers

#endif
