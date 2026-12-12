#include "test_framework.hpp"

#include "core/Address.hpp"
#include "core/Entity.hpp"
#include "core/Money.hpp"
#include "exceptions/DeliveryZoneNotCoveredException.hpp"
#include "exceptions/EmptyOrderException.hpp"
#include "exceptions/InsufficientFundsException.hpp"
#include "exceptions/InsufficientStockException.hpp"
#include "exceptions/InvalidOrderException.hpp"
#include "exceptions/InvalidPromoCodeException.hpp"
#include "exceptions/MenuItemUnavailableException.hpp"
#include "exceptions/OrderNotFoundException.hpp"
#include "exceptions/PaymentFailedException.hpp"
#include "exceptions/PizzeriaException.hpp"
#include "exceptions/ReservationConflictException.hpp"
#include "exceptions/TableNotAvailableException.hpp"

#include <cmath>
#include <sstream>
#include <stdexcept>
#include <string>

TEST_CASE(money_basics) {
    const Money zero;
    CHECK(zero.minorUnits() == 0);
    CHECK(zero.currency() == "RUB");
    CHECK(zero.toRubles() == 0.0);

    const Money price(12345);
    CHECK(price.minorUnits() == 12345);
    CHECK(price.currency() == "RUB");
    CHECK(price.toRubles() == 123.45);
    CHECK(price.toString() == "123.45 RUB");

    const Money dollars(500, "USD");
    CHECK(dollars.currency() == "USD");
    CHECK(dollars.toString() == "5.00 USD");

    const Money negative(-150);
    CHECK(negative.toString() == "-1.50 RUB");
}

TEST_CASE(money_arithmetic_and_comparison) {
    const Money first = Money::fromRubles(100.0);
    const Money second = Money::fromRubles(25.5);

    CHECK((first + second).minorUnits() == 12550);
    CHECK((first - second).minorUnits() == 7450);
    CHECK((first * 1.5).minorUnits() == 15000);
    CHECK((first * 0.0).minorUnits() == 0);

    Money accumulated = first;
    accumulated += second;
    CHECK(accumulated == Money::fromRubles(125.5));

    CHECK(first == Money::fromRubles(100.0));
    CHECK(first != second);
    CHECK(second < first);
    CHECK(first > second);
    CHECK(!(first < second));

    std::ostringstream output;
    output << first;
    CHECK(output.str() == "100.00 RUB");
}

TEST_CASE(money_validation) {
    CHECK_THROWS_AS(Money(10, ""), std::invalid_argument);
    CHECK_THROWS_AS(Money::fromRubles(std::nan("")), std::invalid_argument);
    CHECK_THROWS_AS(Money::fromRubles(1.0) * -1.0, std::invalid_argument);
    CHECK_THROWS_AS(Money::fromRubles(1.0) * std::nan(""), std::invalid_argument);

    const Money rubles = Money::fromRubles(10.0);
    const Money dollars(1000, "USD");
    CHECK_THROWS_AS(rubles + dollars, std::invalid_argument);
    CHECK_THROWS_AS(rubles - dollars, std::invalid_argument);
    CHECK_THROWS_AS(rubles == dollars, std::invalid_argument);
    CHECK_THROWS_AS(rubles != dollars, std::invalid_argument);
    CHECK_THROWS_AS(rubles < dollars, std::invalid_argument);
    CHECK_THROWS_AS(rubles > dollars, std::invalid_argument);
    Money mutableMoney = rubles;
    CHECK_THROWS_AS(mutableMoney += dollars, std::invalid_argument);
}

TEST_CASE(address_basics) {
    const Address first("Moscow", "Tverskaya", "1", "5", "101000", 55.7558, 37.6173);
    CHECK(first.city() == "Moscow");
    CHECK(first.street() == "Tverskaya");
    CHECK(first.building() == "1");
    CHECK(first.apartment() == "5");
    CHECK(first.postalCode() == "101000");
    CHECK(first.latitude() == 55.7558);
    CHECK(first.longitude() == 37.6173);
    CHECK(first.format() == "Moscow, Tverskaya 1, apt 5, 101000");

    const Address second("Moscow", "Arbat", "12", "", "", 55.7520, 37.5950);
    CHECK(second.format() == "Moscow, Arbat 12");
    CHECK(first.sameCity(second));
    CHECK(!first.sameCity(Address("Kazan", "Baumana", "2", "", "", 55.79, 49.12)));

    CHECK(first.distanceTo(first) < 0.001);
    const double distance = first.distanceTo(second);
    CHECK(distance > 0.5);
    CHECK(distance < 5.0);
}

TEST_CASE(address_validation) {
    CHECK_THROWS_AS(Address("", "Street", "1", "", "", 0.0, 0.0), std::invalid_argument);
    CHECK_THROWS_AS(Address("City", "", "1", "", "", 0.0, 0.0), std::invalid_argument);
    CHECK_THROWS_AS(Address("City", "Street", "", "", "", 0.0, 0.0), std::invalid_argument);
    CHECK_THROWS_AS(Address("City", "Street", "1", "", "", 91.0, 0.0), std::invalid_argument);
    CHECK_THROWS_AS(Address("City", "Street", "1", "", "", -91.0, 0.0), std::invalid_argument);
    CHECK_THROWS_AS(Address("City", "Street", "1", "", "", 0.0, 181.0), std::invalid_argument);
    CHECK_THROWS_AS(Address("City", "Street", "1", "", "", 0.0, -181.0), std::invalid_argument);

    const Address valid("City", "Street", "1", "", "", 90.0, 180.0);
    CHECK(valid.isValid());
}

TEST_CASE(entity_basics) {
    const Entity first;
    CHECK(first.id() > 0);
    CHECK(first.createdAt() > 0);

    const Entity second;
    CHECK(second.id() != first.id());
    CHECK(!first.sameIdentity(second));

    const Entity explicitId(42);
    CHECK(explicitId.id() == 42);
    CHECK(explicitId.sameIdentity(Entity(42)));

    CHECK_THROWS_AS(Entity(0), std::invalid_argument);
}

TEST_CASE(exception_codes) {
    const PizzeriaException base("base", 7);
    CHECK(std::string(base.what()) == "base");
    CHECK(base.code() == 7);

    CHECK(InvalidOrderException("x").code() == 1001);
    CHECK(OrderNotFoundException("x").code() == 1002);
    CHECK(EmptyOrderException("x").code() == 1003);
    CHECK(MenuItemUnavailableException("x").code() == 1004);
    CHECK(InsufficientStockException("x").code() == 1005);
    CHECK(InvalidPromoCodeException("x").code() == 1006);
    CHECK(PaymentFailedException("x").code() == 1007);
    CHECK(InsufficientFundsException("x").code() == 1008);
    CHECK(TableNotAvailableException("x").code() == 1009);
    CHECK(ReservationConflictException("x").code() == 1010);
    CHECK(DeliveryZoneNotCoveredException("x").code() == 1011);
}
