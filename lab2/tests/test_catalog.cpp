#include "test_framework.hpp"
#include "test_helpers.hpp"

#include "catalog/Dough.hpp"
#include "catalog/Drink.hpp"
#include "catalog/Ingredient.hpp"
#include "catalog/Menu.hpp"
#include "catalog/MenuCategory.hpp"
#include "catalog/MenuItem.hpp"
#include "catalog/Pizza.hpp"
#include "catalog/PizzaSize.hpp"
#include "catalog/Recipe.hpp"
#include "catalog/Sauce.hpp"
#include "catalog/Topping.hpp"
#include "core/Money.hpp"

#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

class DummyMenuItem : public MenuItem {
public:
    using MenuItem::MenuItem;

    Money calculatePrice() const override {
        return basePrice_;
    }

    double calculateCalories() const override {
        return 1.0;
    }

    std::string category() const override {
        return "Dummy";
    }

    std::unique_ptr<MenuItem> clone() const override {
        return std::make_unique<DummyMenuItem>(*this);
    }

    void checkAvailable() const {
        ensureAvailable();
    }
};

Dough makeDough(Dough::Type type = Dough::Type::Classic,
                double factor = 1.0,
                const std::string& description = "Classic") {
    return Dough(type, description, factor);
}

Sauce makeSauce(const std::string& name = "Tomato",
                int spiciness = 0,
                double factor = 1.0,
                bool vegetarian = true) {
    return Sauce(name, spiciness, factor, vegetarian);
}

PizzaSize makeSize(const std::string& name = "Medium",
                   double diameter = 30.0,
                   double multiplier = 1.0,
                   int slices = 8) {
    return PizzaSize(name, diameter, multiplier, slices);
}

Recipe makeRecipe() {
    Recipe recipe("Recipe", 10);
    recipe.addIngredient(test_helpers::ingredient(), 100.0);
    recipe.addStep("Cook");
    return recipe;
}

Pizza makePizza(std::vector<Topping> toppings = {}) {
    return Pizza("Margherita", "Test pizza", Money::fromRubles(300.0),
                 makeSize(), makeDough(), makeSauce(), makeRecipe(),
                 std::move(toppings));
}

}  // namespace

TEST_CASE(dough_basics) {
    const Dough classic(Dough::Type::Classic, "Classic dough", 1.0);
    CHECK(classic.type() == Dough::Type::Classic);
    CHECK(classic.description() == "Classic dough");
    CHECK(classic.priceFactor() == 1.0);
    CHECK(classic.label() == "Classic dough");
    CHECK(!classic.isGlutenFree());
    CHECK(classic.surcharge(Money::fromRubles(100.0)).minorUnits() == 0);

    const Dough glutenFree(Dough::Type::GlutenFree, "Gluten free", 1.5);
    CHECK(glutenFree.isGlutenFree());
    CHECK(glutenFree.surcharge(Money::fromRubles(100.0)).minorUnits() == 5000);

    const Dough cheaper(Dough::Type::Thin, "Thin", 0.8);
    CHECK(cheaper.surcharge(Money::fromRubles(100.0)).minorUnits() == 0);

    CHECK_THROWS_AS(Dough(Dough::Type::Classic, "", 1.0), std::invalid_argument);
    CHECK_THROWS_AS(Dough(Dough::Type::Classic, "Dough", -0.1), std::invalid_argument);
    CHECK_THROWS_AS(Dough(Dough::Type::Classic, "Dough", std::nan("")),
                    std::invalid_argument);
}

TEST_CASE(drink_basics) {
    Drink drink("Cola", "Chilled", Money::fromRubles(120.0), 500, "ColaCo", false, 42.0);
    CHECK(drink.name() == "Cola");
    CHECK(drink.description() == "Chilled");
    CHECK(drink.basePrice() == Money::fromRubles(120.0));
    CHECK(drink.volumeMl() == 500);
    CHECK(drink.brand() == "ColaCo");
    CHECK(!drink.isAlcoholic());
    CHECK(drink.calculatePrice() == Money::fromRubles(120.0));
    CHECK(drink.calculateCalories() == 210.0);
    CHECK(drink.category() == "Drink");
    CHECK(drink.describe().find("500 ml") != std::string::npos);

    auto clone = drink.clone();
    CHECK(clone != nullptr);
    CHECK(clone->name() == "Cola");
    CHECK(clone->calculatePrice() == Money::fromRubles(120.0));

    Drink beer("Beer", "Cold", Money::fromRubles(200.0), 330, "Brew", true, 50.0);
    CHECK(beer.isAlcoholic());
    CHECK(beer.describe().find("alcoholic") != std::string::npos);

    Drink unavailable("Water", "Still", Money::fromRubles(50.0), 500, "Aqua", false,
                      0.0, false);
    CHECK(!unavailable.isAvailable());
    CHECK(unavailable.describe().find("unavailable") != std::string::npos);

    CHECK_THROWS_AS(Drink("X", "d", Money::fromRubles(1.0), 0, "B", false, 1.0),
                    std::invalid_argument);
    CHECK_THROWS_AS(Drink("X", "d", Money::fromRubles(1.0), 100, "", false, 1.0),
                    std::invalid_argument);
    CHECK_THROWS_AS(Drink("X", "d", Money::fromRubles(1.0), 100, "B", false, -1.0),
                    std::invalid_argument);
    CHECK_THROWS_AS(Drink("X", "d", Money::fromRubles(1.0), 100, "B", false,
                          std::nan("")),
                    std::invalid_argument);
}

TEST_CASE(ingredient_basics) {
    const Ingredient flour("Flour", Ingredient::Unit::Gram, Money::fromRubles(0.1),
                           3.6, {"Gluten", "Wheat"});
    CHECK(flour.name() == "Flour");
    CHECK(flour.unit() == Ingredient::Unit::Gram);
    CHECK(flour.costPerUnit() == Money::fromRubles(0.1));
    CHECK(flour.caloriesPerUnit() == 3.6);
    CHECK(flour.isVegetarian());
    CHECK(flour.costFor(100.0) == Money::fromRubles(10.0));
    CHECK(flour.caloriesFor(100.0) == 360.0);
    CHECK(flour.containsAllergen("gluten"));
    CHECK(flour.containsAllergen("WHEAT"));
    CHECK(!flour.containsAllergen("Milk"));
    CHECK(!flour.containsAllergen("glute"));
    CHECK(flour.unitLabel() == "g");

    const Ingredient milk("Milk", Ingredient::Unit::Milliliter, Money::fromRubles(0.2),
                          0.5, {"Milk"}, false);
    CHECK(milk.unitLabel() == "ml");
    CHECK(!milk.isVegetarian());

    const Ingredient egg("Egg", Ingredient::Unit::Piece, Money::fromRubles(5.0), 70.0);
    CHECK(egg.unitLabel() == "pcs");

    CHECK_THROWS_AS(Ingredient("", Ingredient::Unit::Gram, Money(), 1.0),
                    std::invalid_argument);
    CHECK_THROWS_AS(Ingredient("Bad", Ingredient::Unit::Gram, Money(-1), 1.0),
                    std::invalid_argument);
    CHECK_THROWS_AS(Ingredient("Bad", Ingredient::Unit::Gram, Money(), -1.0),
                    std::invalid_argument);
    CHECK_THROWS_AS(Ingredient("Bad", Ingredient::Unit::Gram, Money(), std::nan("")),
                    std::invalid_argument);
    CHECK_THROWS_AS(flour.costFor(-1.0), std::invalid_argument);
    CHECK_THROWS_AS(flour.costFor(std::nan("")), std::invalid_argument);
    CHECK_THROWS_AS(flour.caloriesFor(-1.0), std::invalid_argument);
    CHECK_THROWS_AS(flour.caloriesFor(std::nan("")), std::invalid_argument);
}

TEST_CASE(menu_item_base) {
    DummyMenuItem item("Dummy", "Description", Money::fromRubles(10.0));
    CHECK(item.name() == "Dummy");
    CHECK(item.description() == "Description");
    CHECK(item.basePrice() == Money::fromRubles(10.0));
    CHECK(item.isAvailable());
    CHECK(item.calculatePrice() == Money::fromRubles(10.0));
    CHECK(item.calculateCalories() == 1.0);
    CHECK(item.category() == "Dummy");
    CHECK(item.describe().find("Dummy") != std::string::npos);
    item.checkAvailable();

    item.setAvailable(false);
    CHECK(!item.isAvailable());
    CHECK(item.describe().find("unavailable") != std::string::npos);
    CHECK_THROWS_AS(item.checkAvailable(), std::runtime_error);

    CHECK_THROWS_AS(DummyMenuItem("", "Description", Money()), std::invalid_argument);
    CHECK_THROWS_AS(DummyMenuItem("Name", "Description", Money(-1)),
                    std::invalid_argument);
}

TEST_CASE(menu_category_basics) {
    MenuCategory category("Pizzas", 1);
    CHECK(category.title() == "Pizzas");
    CHECK(category.sortOrder() == 1);
    CHECK(category.empty());
    CHECK(category.itemCount() == 0);
    CHECK(category.findItem("Missing") == nullptr);
    CHECK(category.availableItems().empty());

    MenuItem& added = category.addItem(test_helpers::drink("Cola", 100.0));
    CHECK(added.name() == "Cola");
    CHECK(!category.empty());
    CHECK(category.itemCount() == 1);
    CHECK(category.findItem("Cola") == &added);
    CHECK(category.findItem("Missing") == nullptr);
    CHECK(category.availableItems().size() == 1);

    category.addItem(test_helpers::drink("Water", 50.0));
    category.addItem(test_helpers::drink("Juice", 150.0, false));
    CHECK(category.availableItems().size() == 2);
    category.sortByPrice();
    CHECK(category.items().front()->name() == "Water");
    CHECK(category.items().back()->name() == "Juice");

    CHECK_THROWS_AS(category.addItem(nullptr), std::invalid_argument);
    CHECK_THROWS_AS(category.addItem(test_helpers::drink("Cola")), std::invalid_argument);

    CHECK(category.removeItem("Water"));
    CHECK(!category.removeItem("Water"));
    CHECK(category.itemCount() == 2);

    MenuCategory copy(category);
    CHECK(copy.title() == "Pizzas");
    CHECK(copy.itemCount() == 2);
    CHECK(copy.findItem("Cola") != nullptr);

    MenuCategory assigned("Other", 2);
    assigned = category;
    CHECK(assigned.title() == "Pizzas");
    CHECK(assigned.itemCount() == 2);

    MenuCategory selfAssigned("Self");
    selfAssigned = selfAssigned;
    CHECK(selfAssigned.title() == "Self");

    MenuCategory other("Other", 3);
    other.addItem(test_helpers::drink("Tea"));
    other.swap(category);
    CHECK(other.title() == "Pizzas");
    CHECK(category.title() == "Other");

    CHECK_THROWS_AS(MenuCategory(""), std::invalid_argument);
}

TEST_CASE(menu_basics) {
    Menu menu;
    CHECK(menu.empty());
    CHECK(menu.itemCount() == 0);
    CHECK(menu.version().empty());
    CHECK(menu.updatedAt().empty());
    CHECK(menu.findCategory("Pizzas") == nullptr);
    CHECK(menu.findItem("Cola") == nullptr);

    MenuCategory pizzas("Pizzas", 1);
    pizzas.addItem(test_helpers::drink("Cola", 100.0));
    MenuCategory drinks("Drinks", 2);
    drinks.addItem(test_helpers::drink("Water", 50.0));
    drinks.addItem(test_helpers::drink("Juice", 150.0, false));

    menu.addCategory(std::move(pizzas));
    menu.addCategory(std::move(drinks));
    CHECK(!menu.empty());
    CHECK(menu.itemCount() == 3);
    CHECK(menu.findCategory("Pizzas") != nullptr);
    CHECK(menu.findCategory("Missing") == nullptr);
    CHECK(menu.findItem("Cola") != nullptr);
    CHECK(menu.findItem("Missing") == nullptr);
    CHECK(menu.availableItems().size() == 2);
    CHECK(menu.itemsCheaperThan(Money::fromRubles(100.0)).size() == 1);

    CHECK_THROWS_AS(menu.addCategory(MenuCategory("Pizzas")), std::invalid_argument);

    menu.publish("1.0");
    CHECK(menu.version() == "1.0");
    CHECK(!menu.updatedAt().empty());
    CHECK_THROWS_AS(menu.publish(""), std::invalid_argument);

    CHECK(menu.removeCategory("Drinks"));
    CHECK(!menu.removeCategory("Drinks"));
    CHECK(menu.itemCount() == 1);

    const Menu& constMenu = menu;
    CHECK(constMenu.findCategory("Pizzas") != nullptr);
    CHECK(constMenu.findCategory("Drinks") == nullptr);
    CHECK(constMenu.findItem("Cola") != nullptr);
    CHECK(constMenu.findItem("Water") == nullptr);
}

TEST_CASE(pizza_size_basics) {
    const PizzaSize medium("Medium", 30.0, 1.0, 8);
    CHECK(medium.name() == "Medium");
    CHECK(medium.diameterCm() == 30.0);
    CHECK(medium.priceMultiplier() == 1.0);
    CHECK(medium.slices() == 8);
    CHECK(medium.priceFor(Money::fromRubles(100.0)) == Money::fromRubles(100.0));
    CHECK(medium.area() > 700.0);
    CHECK(medium.area() < 710.0);
    CHECK(medium.sliceArea() == medium.area() / 8.0);
    CHECK(medium.label() == "Medium (30 cm)");

    CHECK_THROWS_AS(PizzaSize("", 30.0, 1.0, 8), std::invalid_argument);
    CHECK_THROWS_AS(PizzaSize("M", 0.0, 1.0, 8), std::invalid_argument);
    CHECK_THROWS_AS(PizzaSize("M", -1.0, 1.0, 8), std::invalid_argument);
    CHECK_THROWS_AS(PizzaSize("M", std::nan(""), 1.0, 8), std::invalid_argument);
    CHECK_THROWS_AS(PizzaSize("M", 30.0, 0.0, 8), std::invalid_argument);
    CHECK_THROWS_AS(PizzaSize("M", 30.0, std::nan(""), 8), std::invalid_argument);
    CHECK_THROWS_AS(PizzaSize("M", 30.0, 1.0, 0), std::invalid_argument);
}

TEST_CASE(recipe_basics) {
    Recipe recipe("Dough", 20);
    CHECK(recipe.title() == "Dough");
    CHECK(recipe.cookingMinutes() == 20);
    CHECK(recipe.steps().empty());
    CHECK(recipe.ingredients().empty());
    CHECK(recipe.totalCost() == Money());

    recipe.addStep("Mix");
    recipe.addStep("Bake");
    CHECK(recipe.steps().size() == 2);

    const Ingredient flour = test_helpers::ingredient("Flour", Ingredient::Unit::Gram,
                                                      0.1, 3.6);
    recipe.addIngredient(flour, 100.0);
    recipe.addIngredient(test_helpers::ingredient("Water", Ingredient::Unit::Milliliter,
                                                  0.01, 0.0),
                         50.0);
    CHECK(recipe.ingredients().size() == 2);
    CHECK(recipe.totalCost() == Money::fromRubles(10.5));
    CHECK(recipe.totalCalories() == 360.0);
    recipe.validate();

    Recipe empty("Empty", 5);
    CHECK_THROWS_AS(empty.validate(), std::runtime_error);
    empty.addStep("Step");
    CHECK_THROWS_AS(empty.validate(), std::runtime_error);
    empty.addIngredient(flour, 1.0);
    empty.validate();

    CHECK_THROWS_AS(Recipe("", 10), std::invalid_argument);
    CHECK_THROWS_AS(Recipe("R", 0), std::invalid_argument);
    CHECK_THROWS_AS(Recipe("R", -1), std::invalid_argument);
    CHECK_THROWS_AS(recipe.addStep(""), std::invalid_argument);
    CHECK_THROWS_AS(recipe.addIngredient(flour, 0.0), std::invalid_argument);
    CHECK_THROWS_AS(recipe.addIngredient(flour, -1.0), std::invalid_argument);
    CHECK_THROWS_AS(recipe.addIngredient(flour, std::nan("")), std::invalid_argument);
}

TEST_CASE(sauce_basics) {
    const Sauce tomato("Tomato", 0, 1.0, true);
    CHECK(tomato.name() == "Tomato");
    CHECK(tomato.spiciness() == 0);
    CHECK(tomato.priceFactor() == 1.0);
    CHECK(tomato.isVegetarian());
    CHECK(!tomato.isSpicy());
    CHECK(tomato.label() == "Tomato");
    CHECK(tomato.surcharge(Money::fromRubles(100.0)).minorUnits() == 0);

    const Sauce spicy("Spicy", 3, 1.25, false);
    CHECK(spicy.isSpicy());
    CHECK(!spicy.isVegetarian());
    CHECK(spicy.surcharge(Money::fromRubles(100.0)).minorUnits() == 2500);

    const Sauce cheap("Mild", 1, 0.5, true);
    CHECK(cheap.surcharge(Money::fromRubles(100.0)).minorUnits() == 0);

    CHECK_THROWS_AS(Sauce("", 0, 1.0, true), std::invalid_argument);
    CHECK_THROWS_AS(Sauce("S", -1, 1.0, true), std::invalid_argument);
    CHECK_THROWS_AS(Sauce("S", 6, 1.0, true), std::invalid_argument);
    CHECK_THROWS_AS(Sauce("S", 0, -1.0, true), std::invalid_argument);
    CHECK_THROWS_AS(Sauce("S", 0, std::nan(""), true), std::invalid_argument);
}

TEST_CASE(topping_basics) {
    const Ingredient cheese = test_helpers::ingredient("Cheese", Ingredient::Unit::Gram,
                                                       0.6, 2.5, {"Milk"});
    const Topping topping(cheese, 100.0, Money::fromRubles(60.0));
    CHECK(topping.ingredient().name() == "Cheese");
    CHECK(topping.portion() == 100.0);
    CHECK(topping.extraPrice() == Money::fromRubles(60.0));
    CHECK(topping.cost() == Money::fromRubles(60.0));
    CHECK(topping.calories() == 250.0);
    CHECK(topping.isVegetarian());
    CHECK(topping.describe().find("Cheese") != std::string::npos);

    CHECK_THROWS_AS(Topping(cheese, 0.0, Money()), std::invalid_argument);
    CHECK_THROWS_AS(Topping(cheese, -1.0, Money()), std::invalid_argument);
    CHECK_THROWS_AS(Topping(cheese, std::nan(""), Money()), std::invalid_argument);
    CHECK_THROWS_AS(Topping(cheese, 10.0, Money(-1)), std::invalid_argument);
}

TEST_CASE(pizza_basics) {
    const Ingredient cheese = test_helpers::ingredient("Cheese", Ingredient::Unit::Gram,
                                                       0.6, 2.5);
    const Ingredient basil = test_helpers::ingredient("Basil", Ingredient::Unit::Gram,
                                                      1.0, 0.4);
    const Topping cheeseTopping(cheese, 100.0, Money::fromRubles(60.0));
    const Topping basilTopping(basil, 10.0, Money::fromRubles(30.0));

    Pizza pizza = makePizza({cheeseTopping});
    CHECK(pizza.name() == "Margherita");
    CHECK(pizza.size().name() == "Medium");
    CHECK(pizza.dough().description() == "Classic");
    CHECK(pizza.sauce().name() == "Tomato");
    CHECK(pizza.recipe().title() == "Recipe");
    CHECK(pizza.toppings().size() == 1);
    CHECK(pizza.category() == "Pizza");
    CHECK(pizza.calculatePrice() == Money::fromRubles(360.0));
    CHECK(pizza.calculateCalories() > 0.0);
    CHECK(pizza.foodCost() > Money());
    CHECK(pizza.describe().find("toppings") != std::string::npos);

    pizza.addTopping(basilTopping);
    CHECK(pizza.toppings().size() == 2);
    CHECK_THROWS_AS(pizza.addTopping(cheeseTopping), std::invalid_argument);
    CHECK(pizza.removeTopping("Cheese"));
    CHECK(!pizza.removeTopping("Cheese"));
    CHECK(pizza.toppings().size() == 1);

    auto clone = pizza.clone();
    CHECK(clone != nullptr);
    CHECK(clone->name() == "Margherita");
    CHECK(clone->calculatePrice() == pizza.calculatePrice());

    Pizza plain = makePizza();
    CHECK(plain.toppings().empty());
    CHECK(plain.describe().find("toppings") == std::string::npos);

    Recipe invalidRecipe("Invalid", 5);
    CHECK_THROWS_AS(Pizza("Bad", "Bad", Money::fromRubles(1.0), makeSize(), makeDough(),
                          makeSauce(), invalidRecipe),
                    std::runtime_error);
}
