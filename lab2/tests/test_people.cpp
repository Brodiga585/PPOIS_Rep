#include "test_framework.hpp"
#include "test_helpers.hpp"

#include "core/Money.hpp"
#include "people/Cashier.hpp"
#include "people/Chef.hpp"
#include "people/Courier.hpp"
#include "people/Customer.hpp"
#include "people/Employee.hpp"
#include "people/Person.hpp"
#include "people/Waiter.hpp"

#include <ctime>
#include <stdexcept>
#include <string>

namespace {

const std::time_t kHiredAt = 1600000000;

Cashier makeCashier(const std::string& name = "Olga") {
    return Cashier(name, "+7-900", "olga@example.com",
                   Money::fromRubles(50000.0), kHiredAt);
}

Chef makeChef(Chef::SkillLevel level = Chef::SkillLevel::Commis,
              const std::string& name = "Marco") {
    return Chef(name, "+7-901", "marco@example.com", Money::fromRubles(80000.0),
                kHiredAt, level, "Pizza");
}

Courier makeCourier(Courier::Vehicle vehicle = Courier::Vehicle::Scooter,
                    const std::string& name = "Igor",
                    const std::string& transport = "S-1") {
    return Courier(name, "+7-902", "igor@example.com", Money::fromRubles(40000.0),
                   kHiredAt, vehicle, transport);
}

Waiter makeWaiter(int maxTables = 2, const std::string& name = "Anna") {
    return Waiter(name, "+7-903", "anna@example.com", Money::fromRubles(45000.0),
                  kHiredAt, maxTables);
}

}  // namespace

TEST_CASE(person_basics) {
    Customer customer("Alice", "+7-900", "alice@example.com");
    CHECK(customer.fullName() == "Alice");
    CHECK(customer.phone() == "+7-900");
    CHECK(customer.email() == "alice@example.com");
    CHECK(customer.role() == "Customer");
    CHECK(customer.describe().find("Customer") != std::string::npos);
    CHECK(customer.describe().find("alice@example.com") != std::string::npos);

    customer.setPhone("+7-901");
    CHECK(customer.phone() == "+7-901");
    customer.setEmail("new@example.com");
    CHECK(customer.email() == "new@example.com");
    customer.setEmail("");
    CHECK(customer.email().empty());
    CHECK(customer.describe().find("alice@example.com") == std::string::npos);

    CHECK_THROWS_AS(Customer("", "+7-900", "a@b"), std::invalid_argument);
    CHECK_THROWS_AS(Customer("Alice", "", "a@b"), std::invalid_argument);
    CHECK_THROWS_AS(Customer("Alice", "+7-900", "invalid"), std::invalid_argument);
    CHECK_THROWS_AS(customer.setPhone(""), std::invalid_argument);
    CHECK_THROWS_AS(customer.setEmail("invalid"), std::invalid_argument);
}

TEST_CASE(employee_basics) {
    Cashier cashier = makeCashier();
    CHECK(cashier.monthlySalary() == Money::fromRubles(50000.0));
    CHECK(cashier.hiredAt() == kHiredAt);
    CHECK(cashier.status() == Employee::Status::Active);
    CHECK(cashier.isActive());
    CHECK(cashier.statusLabel() == "Active");
    CHECK(cashier.yearsOfService(kHiredAt) == 0);
    CHECK(cashier.yearsOfService(kHiredAt - 100) == 0);
    CHECK(cashier.yearsOfService(kHiredAt + static_cast<std::time_t>(365.25 * 86400.0 * 2)) == 2);

    cashier.setMonthlySalary(Money::fromRubles(60000.0));
    CHECK(cashier.monthlySalary() == Money::fromRubles(60000.0));
    CHECK_THROWS_AS(cashier.setMonthlySalary(Money(-1)), std::invalid_argument);

    cashier.setStatus(Employee::Status::OnLeave);
    CHECK(!cashier.isActive());
    CHECK(cashier.statusLabel() == "On leave");
    cashier.setStatus(Employee::Status::Dismissed);
    CHECK(cashier.statusLabel() == "Dismissed");
    CHECK_THROWS_AS(cashier.registerOrder(), std::logic_error);
    cashier.setStatus(Employee::Status::Active);
    CHECK(cashier.describe().find("Active") != std::string::npos);

    CHECK_THROWS_AS(Cashier("X", "+7", "x@y", Money(-1), kHiredAt),
                    std::invalid_argument);
    CHECK_THROWS_AS(Cashier("X", "+7", "x@y", Money(), 0), std::invalid_argument);
}

TEST_CASE(cashier_basics) {
    Cashier cashier = makeCashier();
    CHECK(cashier.processedOrders() == 0);
    CHECK(cashier.collected() == Money());
    CHECK(cashier.role() == "Cashier");

    cashier.registerOrder();
    CHECK(cashier.processedOrders() == 1);

    cashier.recordPayment(Money::fromRubles(100.0));
    CHECK(cashier.collected() == Money::fromRubles(100.0));
    cashier.recordRefund(Money::fromRubles(40.0));
    CHECK(cashier.collected() == Money::fromRubles(60.0));

    CHECK_THROWS_AS(cashier.recordPayment(Money(-1)), std::invalid_argument);
    CHECK_THROWS_AS(cashier.recordRefund(Money(-1)), std::invalid_argument);
    CHECK_THROWS_AS(cashier.recordRefund(Money::fromRubles(1000.0)),
                    std::invalid_argument);
    CHECK(cashier.describe().find("orders 1") != std::string::npos);
}

TEST_CASE(chef_basics) {
    Chef chef = makeChef(Chef::SkillLevel::Commis);
    CHECK(chef.role() == "Chef");
    CHECK(chef.skillLevel() == Chef::SkillLevel::Commis);
    CHECK(chef.specialty() == "Pizza");
    CHECK(chef.activeTickets() == 0);
    CHECK(chef.capacity() == 2);
    CHECK(chef.canTakeTicket());
    CHECK(chef.describe().find("Pizza") != std::string::npos);

    chef.beginTicket();
    chef.beginTicket();
    CHECK(chef.activeTickets() == 2);
    CHECK(!chef.canTakeTicket());
    CHECK_THROWS_AS(chef.beginTicket(), std::logic_error);
    chef.finishTicket();
    CHECK(chef.activeTickets() == 1);
    chef.finishTicket();
    CHECK_THROWS_AS(chef.finishTicket(), std::logic_error);

    Chef head = makeChef(Chef::SkillLevel::HeadChef);
    CHECK(head.capacity() == 5);
    CHECK(head.skillLevel() == Chef::SkillLevel::HeadChef);

    chef.setStatus(Employee::Status::OnLeave);
    CHECK(!chef.canTakeTicket());
    CHECK_THROWS_AS(chef.beginTicket(), std::logic_error);

    CHECK_THROWS_AS(Chef("X", "+7", "x@y", Money(), kHiredAt,
                         Chef::SkillLevel::Commis, ""),
                    std::invalid_argument);
}

TEST_CASE(courier_basics) {
    Courier courier = makeCourier(Courier::Vehicle::Scooter, "Igor", "S-101");
    CHECK(courier.role() == "Courier");
    CHECK(courier.vehicle() == Courier::Vehicle::Scooter);
    CHECK(courier.transportNumber() == "S-101");
    CHECK(courier.isAvailable());
    CHECK(courier.completedDeliveries() == 0);
    CHECK(courier.vehicleLabel() == "Scooter");
    CHECK(courier.describe().find("S-101") != std::string::npos);

    courier.startDelivery();
    CHECK(!courier.isAvailable());
    CHECK_THROWS_AS(courier.startDelivery(), std::logic_error);
    courier.completeDelivery();
    CHECK(courier.isAvailable());
    CHECK(courier.completedDeliveries() == 1);
    CHECK_THROWS_AS(courier.completeDelivery(), std::logic_error);

    courier.setStatus(Employee::Status::OnLeave);
    CHECK(!courier.isAvailable());
    CHECK_THROWS_AS(courier.startDelivery(), std::logic_error);

    CHECK(makeCourier(Courier::Vehicle::Foot).vehicleLabel() == "On foot");
    CHECK(makeCourier(Courier::Vehicle::Bicycle).vehicleLabel() == "Bicycle");
    CHECK(makeCourier(Courier::Vehicle::Car).vehicleLabel() == "Car");
    CHECK(makeCourier(Courier::Vehicle::Car, "X", "").describe().find("Car") !=
          std::string::npos);
}

TEST_CASE(customer_basics) {
    Customer customer("Alice", "+7-900", "alice@example.com");
    CHECK(!customer.address().has_value());
    CHECK(customer.ordersPlaced() == 0);
    CHECK(customer.totalSpent() == Money());
    CHECK(customer.describe().find("spent") != std::string::npos);
    CHECK(customer.describe().find("Moscow") == std::string::npos);

    customer.setAddress(test_helpers::address());
    CHECK(customer.address().has_value());
    CHECK(customer.address()->city() == "Moscow");
    CHECK(customer.describe().find("Moscow") != std::string::npos);

    customer.registerOrder();
    customer.registerOrder();
    CHECK(customer.ordersPlaced() == 2);

    customer.addSpending(Money::fromRubles(250.0));
    CHECK(customer.totalSpent() == Money::fromRubles(250.0));
    CHECK_THROWS_AS(customer.addSpending(Money(-1)), std::invalid_argument);

    Customer withAddress("Bob", "+7-901", "bob@example.com",
                         test_helpers::address("Kazan"));
    CHECK(withAddress.address().has_value());
}

TEST_CASE(waiter_basics) {
    Waiter waiter = makeWaiter(2);
    CHECK(waiter.role() == "Waiter");
    CHECK(waiter.maxTables() == 2);
    CHECK(waiter.assignedTables() == 0);
    CHECK(waiter.canTakeTable());
    CHECK(waiter.tips() == Money());
    CHECK(waiter.describe().find("tables 0/2") != std::string::npos);

    waiter.assignTable();
    waiter.assignTable();
    CHECK(waiter.assignedTables() == 2);
    CHECK(!waiter.canTakeTable());
    CHECK_THROWS_AS(waiter.assignTable(), std::logic_error);
    waiter.releaseTable();
    CHECK(waiter.assignedTables() == 1);
    waiter.releaseTable();
    CHECK_THROWS_AS(waiter.releaseTable(), std::logic_error);

    waiter.addTip(Money::fromRubles(100.0));
    CHECK(waiter.tips() == Money::fromRubles(100.0));
    CHECK_THROWS_AS(waiter.addTip(Money(-1)), std::invalid_argument);

    waiter.setStatus(Employee::Status::OnLeave);
    CHECK(!waiter.canTakeTable());
    CHECK_THROWS_AS(waiter.assignTable(), std::logic_error);

    CHECK_THROWS_AS(Waiter("X", "+7", "x@y", Money(), kHiredAt, 0),
                    std::invalid_argument);
}
