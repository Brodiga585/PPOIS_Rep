#include "test_framework.hpp"
#include "test_helpers.hpp"

#include "core/Money.hpp"
#include "exceptions/InvalidOrderException.hpp"
#include "ordering/Order.hpp"
#include "ordering/TakeawayOrder.hpp"
#include "people/Cashier.hpp"
#include "people/Chef.hpp"
#include "people/Courier.hpp"
#include "people/Customer.hpp"
#include "people/Waiter.hpp"
#include "quality/Complaint.hpp"
#include "services/KitchenService.hpp"
#include "services/Pizzeria.hpp"

#include <ctime>
#include <stdexcept>
#include <string>

namespace {

Chef makeChef(const std::string& name = "Marco",
              Chef::SkillLevel level = Chef::SkillLevel::Commis) {
    return Chef(name, "+7-900", "marco@example.com", Money::fromRubles(80000.0),
                std::time(nullptr), level, "Pizza");
}

}  // namespace

TEST_CASE(kitchen_service_basics) {
    KitchenService service;
    CHECK(service.size() == 0);
    CHECK(service.queuedCount() == 0);
    CHECK(service.findForOrder(1) == nullptr);
    CHECK(service.pendingTickets().empty());
    CHECK(!service.startNext());
    CHECK(!service.markNextReady());
    CHECK(!service.serveNextReady());

    auto cola = test_helpers::drink("Cola", 100.0);
    TakeawayOrder draft("Draft");
    CHECK_THROWS_AS(service.acceptOrder(draft), InvalidOrderException);

    TakeawayOrder order("Alice");
    order.addItem(*cola, 1);
    order.place();
    Chef chef = makeChef();
    KitchenTicket* ticket = service.acceptOrder(order, &chef, 2, 10);
    CHECK(ticket != nullptr);
    CHECK(service.size() == 1);
    CHECK(service.queuedCount() == 1);
    CHECK(service.findForOrder(order.id()) == ticket);
    CHECK(service.pendingTickets().size() == 1);
    CHECK_THROWS_AS(service.acceptOrder(order), InvalidOrderException);

    CHECK(service.startNext());
    CHECK(order.status() == OrderStatus::Preparing);
    CHECK(ticket->status() == KitchenTicket::Status::Cooking);
    CHECK(chef.activeTickets() == 1);
    CHECK(service.queuedCount() == 0);
    CHECK(service.pendingTickets().size() == 1);

    CHECK(service.markNextReady());
    CHECK(order.status() == OrderStatus::Ready);
    CHECK(ticket->status() == KitchenTicket::Status::Ready);
    CHECK(chef.activeTickets() == 0);
    CHECK(!service.markNextReady());
    CHECK(service.serveNextReady());
    CHECK(ticket->status() == KitchenTicket::Status::Served);
    CHECK(!service.serveNextReady());
    CHECK(service.pendingTickets().empty());

    const KitchenService& constService = service;
    CHECK(constService.findForOrder(order.id()) != nullptr);
    CHECK(constService.findForOrder(999999) == nullptr);
    CHECK(constService.queue().size() == 1);
    CHECK(service.queue().size() == 1);
}

TEST_CASE(kitchen_service_errors) {
    auto cola = test_helpers::drink("Cola", 100.0);

    KitchenService service;
    Chef chef = makeChef();
    chef.beginTicket();
    chef.beginTicket();
    CHECK(!chef.canTakeTicket());

    TakeawayOrder noCapacity("No capacity");
    noCapacity.addItem(*cola, 1);
    noCapacity.place();
    CHECK_THROWS_AS(service.acceptOrder(noCapacity, &chef), std::logic_error);

    TakeawayOrder cancelBeforeStart("Cancel before start");
    cancelBeforeStart.addItem(*cola, 1);
    cancelBeforeStart.place();
    KitchenTicket* ticket = service.acceptOrder(cancelBeforeStart);
    CHECK(ticket != nullptr);
    cancelBeforeStart.cancel();
    CHECK_THROWS_AS(service.startNext(), InvalidOrderException);

    KitchenService second;
    TakeawayOrder notPreparing("Not preparing");
    notPreparing.addItem(*cola, 1);
    notPreparing.place();
    second.acceptOrder(notPreparing);
    CHECK(second.startNext());
    notPreparing.markReady();
    CHECK_THROWS_AS(second.markNextReady(), InvalidOrderException);

    KitchenService third;
    TakeawayOrder chefBusy("Chef busy");
    chefBusy.addItem(*cola, 1);
    chefBusy.place();
    Chef busyChef = makeChef("Busy");
    third.acceptOrder(chefBusy, &busyChef);
    busyChef.beginTicket();
    busyChef.beginTicket();
    CHECK_THROWS_AS(third.startNext(), std::logic_error);
}

TEST_CASE(pizzeria_basics) {
    Pizzeria pizzeria("Pizza Roma", test_helpers::address());
    CHECK(pizzeria.name() == "Pizza Roma");
    CHECK(pizzeria.address().city() == "Moscow");
    CHECK(pizzeria.hall().tableCount() == 4);
    CHECK(pizzeria.delivery().zones().size() == 1);
    CHECK(pizzeria.menu().empty());
    CHECK(pizzeria.inventory().warehouse().empty());
    CHECK(pizzeria.orders().count() == 0);
    CHECK(pizzeria.kitchen().size() == 0);
    CHECK(pizzeria.payments().revenue() == Money());

    const Pizzeria& constPizzeria = pizzeria;
    CHECK(&constPizzeria.menu() == &pizzeria.menu());
    CHECK(&constPizzeria.hall() == &pizzeria.hall());
    CHECK(&constPizzeria.inventory() == &pizzeria.inventory());
    CHECK(&constPizzeria.orders() == &pizzeria.orders());
    CHECK(&constPizzeria.kitchen() == &pizzeria.kitchen());
    CHECK(&constPizzeria.delivery() == &pizzeria.delivery());
    CHECK(&constPizzeria.payments() == &pizzeria.payments());

    Chef& chef = pizzeria.hireChef("Marco", "+7-900", "marco@example.com",
                                   Money::fromRubles(80000.0),
                                   Chef::SkillLevel::HeadChef, "Pizza");
    CHECK(chef.role() == "Chef");
    Waiter& waiter = pizzeria.hireWaiter("Anna", "+7-901", "anna@example.com",
                                         Money::fromRubles(40000.0), 3);
    CHECK(waiter.role() == "Waiter");
    Cashier& cashier = pizzeria.hireCashier("Olga", "+7-902", "olga@example.com",
                                            Money::fromRubles(45000.0));
    CHECK(cashier.role() == "Cashier");
    CHECK(pizzeria.payments().cashier() == &cashier);
    Courier& courier = pizzeria.hireCourier("Igor", "+7-903", "igor@example.com",
                                            Money::fromRubles(35000.0),
                                            Courier::Vehicle::Bicycle, "B-1");
    CHECK(courier.role() == "Courier");
    CHECK(pizzeria.delivery().couriers().size() == 1);
    CHECK(pizzeria.employees().size() == 4);

    CHECK(pizzeria.findEmployee("Marco") == &chef);
    CHECK(pizzeria.findEmployee("Missing") == nullptr);
    const Pizzeria& constStaff = pizzeria;
    CHECK(constStaff.findEmployee("Marco") == &chef);
    CHECK(constStaff.findEmployee("Missing") == nullptr);

    Customer& alice = pizzeria.registerCustomer("Alice", "+7-904", "alice@example.com",
                                                test_helpers::address());
    Customer& bob = pizzeria.registerCustomer("Bob", "+7-905", "bob@example.com");
    CHECK(pizzeria.findCustomer("Alice") == &alice);
    CHECK(pizzeria.findCustomer("Missing") == nullptr);
    CHECK(constStaff.findCustomer("Bob") == &bob);
    CHECK(constStaff.findCustomer("Missing") == nullptr);
    CHECK(pizzeria.customers().size() == 2);
    CHECK_THROWS_AS(pizzeria.registerCustomer("Alice", "+7", "a@b"),
                    std::invalid_argument);

    Reservation& reservation = pizzeria.bookTable(1, alice, 2, 1700000000, 60);
    CHECK(reservation.customerName() == "Alice");
    CHECK(pizzeria.hall().activeReservations().size() == 1);

    Review& review = pizzeria.addReview(alice, 5, "Great", 1);
    CHECK(review.rating() == 5);
    CHECK(pizzeria.reviews().size() == 1);
    CHECK(pizzeria.averageRating() == 5.0);
    pizzeria.addReview(bob, 3, "Okay");
    CHECK(pizzeria.averageRating() == 4.0);

    Complaint& complaint = pizzeria.fileComplaint(alice, Complaint::Category::Food,
                                                  "Cold", 1);
    CHECK(complaint.status() == Complaint::Status::Open);
    CHECK(pizzeria.complaints().size() == 1);
    CHECK(pizzeria.openComplaints() == 1);
    complaint.resolve("Fixed");
    CHECK(pizzeria.openComplaints() == 0);

    CHECK(pizzeria.dashboard().find("Pizza Roma") != std::string::npos);
    CHECK(pizzeria.dashboard().find("Rating: 4") != std::string::npos);

    Pizzeria empty("Empty", test_helpers::address());
    CHECK(empty.averageRating() == 0.0);
    CHECK(empty.openComplaints() == 0);
    CHECK(empty.dashboard().find("Rating: 0") != std::string::npos);

    CHECK_THROWS_AS(Pizzeria("", test_helpers::address()), std::invalid_argument);
}
