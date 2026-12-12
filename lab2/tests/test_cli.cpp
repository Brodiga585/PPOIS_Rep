#include "test_framework.hpp"
#include "test_helpers.hpp"

#include "catalog/Dough.hpp"
#include "catalog/Menu.hpp"
#include "catalog/MenuCategory.hpp"
#include "catalog/Pizza.hpp"
#include "catalog/PizzaSize.hpp"
#include "catalog/Recipe.hpp"
#include "catalog/Sauce.hpp"
#include "catalog/Topping.hpp"
#include "cli/ConsoleUI.hpp"
#include "cli/MainMenu.hpp"
#include "core/Money.hpp"

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

Recipe makeRecipe(const std::string& title = "Recipe") {
    Recipe recipe(title, 10);
    recipe.addIngredient(test_helpers::ingredient(), 100.0);
    recipe.addStep("Cook");
    return recipe;
}

std::unique_ptr<Pizza> makePizza(const std::string& name, double price,
                                 bool withTopping) {
    std::vector<Topping> toppings;
    if (withTopping) {
        toppings.emplace_back(test_helpers::ingredient("Cheese"), 50.0,
                              Money::fromRubles(20.0));
    }
    return std::make_unique<Pizza>(
        name, "Description", Money::fromRubles(price),
        PizzaSize("Medium", 30.0, 1.0, 8),
        Dough(Dough::Type::Classic, "Classic", 1.0),
        Sauce("Tomato", 0, 1.0, true), makeRecipe(name), std::move(toppings));
}

Menu makeMenu() {
    MenuCategory pizzas("Pizzas", 1);
    pizzas.addItem(makePizza("Margherita", 300.0, true));
    pizzas.addItem(makePizza("Pepperoni", 400.0, false));
    MenuCategory drinks("Drinks", 2);
    drinks.addItem(test_helpers::drink("Cola", 100.0));
    drinks.addItem(test_helpers::drink("Water", 50.0, false));

    Menu menu;
    menu.addCategory(std::move(pizzas));
    menu.addCategory(std::move(drinks));
    menu.publish("1.0");
    return menu;
}

}  // namespace

TEST_CASE(console_ui_basics) {
    std::istringstream input("hello\n42\n3.5\ny\nn\nmaybe\ny\n\n");
    std::ostringstream output;
    ConsoleUI ui(input, output);

    ui.printLine("line");
    ui.printBlankLine();
    ui.printHeader("Header");
    ui.printSeparator();
    CHECK(output.str().find("line") != std::string::npos);
    CHECK(output.str().find("Header") != std::string::npos);
    CHECK(output.str().find(std::string(60, '=')) != std::string::npos);

    CHECK(ui.readLine("prompt: ") == "hello");
    CHECK(output.str().find("prompt: ") != std::string::npos);
    CHECK(ui.readInt("int: ", 1, 100) == 42);
    CHECK(ui.readDouble("double: ", 0.0, 10.0) == 3.5);
    CHECK(ui.readYesNo("yes?"));
    CHECK(!ui.readYesNo("no?"));
    CHECK(ui.readYesNo("maybe?"));
    CHECK(output.str().find("Please answer y or n.") != std::string::npos);
    ui.waitForEnter();

    ConsoleUI defaultUi;
    defaultUi.printBlankLine();
}

TEST_CASE(console_ui_invalid_input) {
    std::istringstream intInput("abc\n0\n5\n");
    std::ostringstream intOutput;
    ConsoleUI intUi(intInput, intOutput);
    CHECK(intUi.readInt("value: ", 1, 10) == 5);
    CHECK(intOutput.str().find("Invalid input") != std::string::npos);

    std::istringstream doubleInput("abc\nnan\n5.5\n");
    std::ostringstream doubleOutput;
    ConsoleUI doubleUi(doubleInput, doubleOutput);
    CHECK(doubleUi.readDouble("value: ", 0.0, 10.0) == 5.5);
    CHECK(doubleOutput.str().find("Invalid input") != std::string::npos);

    std::istringstream empty;
    std::ostringstream emptyOutput;
    ConsoleUI closed(empty, emptyOutput);
    CHECK_THROWS_AS(closed.readLine("prompt: "), std::runtime_error);
}

TEST_CASE(main_menu_full_flow) {
    Menu menu = makeMenu();
    std::istringstream input(
        "1\n\n"
        "2\n\n"
        "3\nMargherita\n\n"
        "3\nMissing\n\n"
        "4\n\n"
        "5\n1000\n\n"
        "5\n1\n\n"
        "0\n");
    std::ostringstream output;
    ConsoleUI ui(input, output);
    MainMenu mainMenu(ui, menu);
    mainMenu.run();

    const std::string text = output.str();
    CHECK(text.find("Pizzeria Catalog") != std::string::npos);
    CHECK(text.find("Version: 1.0") != std::string::npos);
    CHECK(text.find("Margherita") != std::string::npos);
    CHECK(text.find("Item not found: Missing") != std::string::npos);
    CHECK(text.find("Size:") != std::string::npos);
    CHECK(text.find("Toppings: Cheese") != std::string::npos);
    CHECK(text.find("Toppings: none") != std::string::npos);
    CHECK(text.find("No items found below this price.") != std::string::npos);
    CHECK(text.find("Goodbye!") != std::string::npos);
}

TEST_CASE(main_menu_empty_menu) {
    Menu menu;
    std::istringstream input(
        "1\n\n"
        "2\n\n"
        "3\nx\n\n"
        "4\n\n"
        "5\n100\n\n"
        "0\n");
    std::ostringstream output;
    ConsoleUI ui(input, output);
    MainMenu mainMenu(ui, menu);
    mainMenu.run();

    const std::string text = output.str();
    CHECK(text.find("Menu is empty.") != std::string::npos);
    CHECK(text.find("No available items.") != std::string::npos);
    CHECK(text.find("Item not found: x") != std::string::npos);
    CHECK(text.find("No pizzas in the menu.") != std::string::npos);
    CHECK(text.find("No items found below this price.") != std::string::npos);
}

TEST_CASE(main_menu_handles_error_and_input_end) {
    Menu menu = makeMenu();
    std::istringstream input("3\n");
    std::ostringstream output;
    ConsoleUI ui(input, output);
    MainMenu mainMenu(ui, menu);
    CHECK_THROWS_AS(mainMenu.run(), std::runtime_error);
    CHECK(output.str().find("Error:") != std::string::npos);
}
