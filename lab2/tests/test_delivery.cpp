#include "test_framework.hpp"
#include "test_helpers.hpp"

#include "core/Address.hpp"
#include "core/Money.hpp"
#include "delivery/CourierAssignment.hpp"
#include "delivery/DeliveryRoute.hpp"
#include "delivery/DeliveryZone.hpp"
#include "exceptions/DeliveryZoneNotCoveredException.hpp"
#include "exceptions/InvalidOrderException.hpp"
#include "finance/OnlinePayment.hpp"
#include "ordering/DeliveryOrder.hpp"
#include "ordering/Order.hpp"
#include "people/Courier.hpp"
#include "services/DeliveryService.hpp"

#include <ctime>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

const std::time_t kNow = std::time(nullptr);

DeliveryZone makeZone(const std::string& name = "Center",
                      double minimum = 0.0,
                      double maximum = 10.0) {
    return DeliveryZone(name, test_helpers::address(), minimum, maximum,
                        Money::fromRubles(99.0), Money::fromRubles(20.0),
                        20, 3.0, Money::fromRubles(300.0));
}

Courier makeCourier(const std::string& name = "Igor") {
    return Courier(name, "+7-900", "igor@example.com", Money::fromRubles(40000.0),
                   kNow, Courier::Vehicle::Scooter, "S-1");
}

void makeReady(Order& order) {
    order.place();
    order.confirm();
    order.startPreparing();
    order.markReady();
}

}  // namespace

TEST_CASE(delivery_zone_basics) {
    const DeliveryZone zone = makeZone("Center", 0.5, 10.0);
    CHECK(zone.name() == "Center");
    CHECK(zone.center().city() == "Moscow");
    CHECK(zone.minimumDistanceKm() == 0.5);
    CHECK(zone.maximumDistanceKm() == 10.0);
    CHECK(zone.baseFee() == Money::fromRubles(99.0));
    CHECK(zone.perKmFee() == Money::fromRubles(20.0));
    CHECK(zone.baseMinutes() == 20);
    CHECK(zone.minutesPerKm() == 3.0);
    CHECK(zone.minimumOrder() == Money::fromRubles(300.0));

    const Address center = test_helpers::address();
    const Address nearby = test_helpers::address("Moscow", "Arbat", "12", "", "", 55.7520,
                                                 37.5950);
    const Address far = test_helpers::address("Moscow", "Far", "1", "", "", 56.8, 37.6);
    const Address otherCity = test_helpers::address("Kazan", "Baumana", "2", "", "", 55.79,
                                                    49.12);

    CHECK(zone.distanceTo(center) < 0.001);
    CHECK(!zone.covers(center));
    CHECK(zone.covers(nearby));
    CHECK(!zone.covers(far));
    CHECK(!zone.covers(otherCity));
    CHECK_THROWS_AS(zone.ensureCovered(center), DeliveryZoneNotCoveredException);
    CHECK_THROWS_AS(zone.deliveryFee(center), DeliveryZoneNotCoveredException);
    CHECK_THROWS_AS(zone.estimatedMinutes(center), DeliveryZoneNotCoveredException);

    const Money fee = zone.deliveryFee(nearby);
    CHECK(fee > Money::fromRubles(99.0));
    CHECK(zone.estimatedMinutes(nearby) >= 20);
    CHECK(zone.meetsMinimum(Money::fromRubles(300.0)));
    CHECK(zone.meetsMinimum(Money::fromRubles(500.0)));
    CHECK(!zone.meetsMinimum(Money::fromRubles(299.0)));
    CHECK(zone.describe().find("Center") != std::string::npos);

    CHECK_THROWS_AS(DeliveryZone("", test_helpers::address(), 0.0, 10.0, Money(),
                                 Money(), 10, 1.0),
                    std::invalid_argument);
    CHECK_THROWS_AS(DeliveryZone("Z", test_helpers::address(), -1.0, 10.0, Money(),
                                 Money(), 10, 1.0),
                    std::invalid_argument);
    CHECK_THROWS_AS(DeliveryZone("Z", test_helpers::address(), 0.0, 0.0, Money(),
                                 Money(), 10, 1.0),
                    std::invalid_argument);
    CHECK_THROWS_AS(DeliveryZone("Z", test_helpers::address(), 0.0, 10.0, Money(-1),
                                 Money(), 10, 1.0),
                    std::invalid_argument);
    CHECK_THROWS_AS(DeliveryZone("Z", test_helpers::address(), 0.0, 10.0, Money(),
                                 Money(-1), 10, 1.0),
                    std::invalid_argument);
    CHECK_THROWS_AS(DeliveryZone("Z", test_helpers::address(), 0.0, 10.0, Money(),
                                 Money(), -1, 1.0),
                    std::invalid_argument);
    CHECK_THROWS_AS(DeliveryZone("Z", test_helpers::address(), 0.0, 10.0, Money(),
                                 Money(), 10, -1.0),
                    std::invalid_argument);
    CHECK_THROWS_AS(DeliveryZone("Z", test_helpers::address(), 0.0, 10.0, Money(),
                                 Money(), 10, 1.0, Money(-1)),
                    std::invalid_argument);
}

TEST_CASE(delivery_route_basics) {
    DeliveryRoute route(test_helpers::address());
    CHECK(route.start().city() == "Moscow");
    CHECK(route.stopCount() == 0);
    CHECK(route.empty());
    CHECK(route.stops().empty());
    CHECK(route.totalDistance() == 0.0);
    CHECK(route.estimatedMinutes(30.0, 5) == 0);
    CHECK(route.describe().find("0 stops") != std::string::npos);

    route.optimize();
    CHECK(route.stopCount() == 0);

    route.addStop(test_helpers::address("Moscow", "Arbat", "12", "", "", 55.7520,
                                        37.5950),
                  "Alice");
    route.addStop(test_helpers::address("Moscow", "Novy Arbat", "20", "", "", 55.7500,
                                        37.5900),
                  "");
    CHECK(route.stopCount() == 2);
    CHECK(!route.empty());
    CHECK(route.totalDistance() > 0.0);
    CHECK(route.estimatedMinutes(30.0, 5) > 0);
    CHECK(route.describe().find("Alice") != std::string::npos);

    route.optimize();
    CHECK(route.stopCount() == 2);

    route.clear();
    CHECK(route.empty());

    CHECK_THROWS_AS(route.estimatedMinutes(0.0, 5), std::invalid_argument);
    CHECK_THROWS_AS(route.estimatedMinutes(-1.0, 5), std::invalid_argument);
    CHECK_THROWS_AS(route.estimatedMinutes(30.0, -1), std::invalid_argument);
}

TEST_CASE(courier_assignment_basics) {
    Courier courier = makeCourier();
    DeliveryOrder order("Alice", test_helpers::address(), nullptr, kNow + 3600);
    CourierAssignment assignment(&courier, &order);

    CHECK(assignment.courier() == &courier);
    CHECK(assignment.order() == &order);
    CHECK(assignment.status() == CourierAssignment::Status::Assigned);
    CHECK(assignment.isActive());
    CHECK(assignment.assignedAt() > 0);
    CHECK(assignment.pickedUpAt() == 0);
    CHECK(assignment.deliveredAt() == 0);
    CHECK(assignment.durationMinutes(kNow) == 0);
    CHECK(assignment.statusLabel() == "Assigned");
    CHECK(assignment.describe().find("Assigned") != std::string::npos);
    CHECK(!assignment.isLate(kNow));

    assignment.confirmPickup();
    CHECK(assignment.status() == CourierAssignment::Status::OnTheWay);
    CHECK(assignment.pickedUpAt() > 0);
    CHECK(assignment.statusLabel() == "On the way");
    CHECK(assignment.durationMinutes(assignment.pickedUpAt() + 120) == 2);
    CHECK_THROWS_AS(assignment.confirmPickup(), std::logic_error);

    assignment.complete();
    CHECK(assignment.status() == CourierAssignment::Status::Delivered);
    CHECK(assignment.deliveredAt() > 0);
    CHECK(assignment.statusLabel() == "Delivered");
    CHECK(!assignment.isActive());
    CHECK_THROWS_AS(assignment.complete(), std::logic_error);
    CHECK_THROWS_AS(assignment.cancel(), std::logic_error);

    CourierAssignment cancelled(&courier, &order);
    cancelled.cancel();
    CHECK(cancelled.status() == CourierAssignment::Status::Cancelled);
    CHECK(cancelled.statusLabel() == "Cancelled");
    CHECK(!cancelled.isActive());
    CHECK(!cancelled.isLate(kNow + 7200));
    CHECK_THROWS_AS(cancelled.cancel(), std::logic_error);

    CourierAssignment wrong(&courier, &order);
    CHECK_THROWS_AS(wrong.complete(), std::logic_error);

    DeliveryOrder lateOrder("Bob", test_helpers::address(), nullptr, kNow - 3600);
    CourierAssignment late(&courier, &lateOrder);
    CHECK(late.isLate(kNow));

    CHECK_THROWS_AS(CourierAssignment(nullptr, &order), std::invalid_argument);
    CHECK_THROWS_AS(CourierAssignment(&courier, nullptr), std::invalid_argument);
}

TEST_CASE(delivery_service_basics) {
    DeliveryService service;
    CHECK(service.zones().empty());
    CHECK(service.couriers().empty());
    CHECK(service.availableCourier() == nullptr);
    CHECK(service.findAssignment(1) == nullptr);
    CHECK(service.activeAssignments() == 0);

    DeliveryZone& zone = service.addZone(makeZone());
    CHECK(zone.name() == "Center");
    CHECK(service.zones().size() == 1);
    CHECK_THROWS_AS(service.addZone(makeZone()), std::invalid_argument);

    const Address home = test_helpers::address("Moscow", "Arbat", "12", "", "", 55.7520,
                                               37.5950);
    CHECK(service.findZoneFor(home) == &zone);
    CHECK(service.findZoneFor(test_helpers::address("Kazan")) == nullptr);

    Courier courier = makeCourier();
    service.registerCourier(&courier);
    CHECK(service.couriers().size() == 1);
    CHECK(service.availableCourier() == &courier);
    CHECK_THROWS_AS(service.registerCourier(nullptr), std::invalid_argument);
    CHECK_THROWS_AS(service.registerCourier(&courier), std::invalid_argument);

    DeliveryOrder noCourierOrder("No courier", home);
    DeliveryService emptyService;
    CHECK_THROWS_AS(emptyService.assign(noCourierOrder), std::runtime_error);

    DeliveryOrder order("Alice", home);
    CourierAssignment& assignment = service.assign(order);
    CHECK(assignment.courier() == &courier);
    CHECK(order.zone() == &zone);
    CHECK(order.courier() == &courier);
    CHECK(service.findAssignment(order.id()) == &assignment);
    CHECK(service.activeAssignments() == 1);
    CHECK(!courier.isAvailable());

    const DeliveryService& constService = service;
    CHECK(constService.findAssignment(order.id()) != nullptr);
    CHECK(constService.findAssignment(999999) == nullptr);

    CHECK_THROWS_AS(service.assign(order, courier), std::logic_error);

    DeliveryOrder uncovered("Bob", test_helpers::address("Kazan", "Baumana", "2", "", "",
                                                          55.79, 49.12));
    CHECK_THROWS_AS(service.assign(uncovered, courier),
                    DeliveryZoneNotCoveredException);

    DeliveryOrder paid("Paid", home);
    paid.addItem(*test_helpers::drink(), 1);
    paid.setPayment(std::make_unique<OnlinePayment>(paid.total(), "PayFast", "acc"));
    paid.checkout();
    CHECK_THROWS_AS(service.assign(paid, courier), InvalidOrderException);

    CHECK(!service.dispatch(999999));
    CHECK_THROWS_AS(service.dispatch(order.id()), InvalidOrderException);

    order.addItem(*test_helpers::drink(), 1);
    makeReady(order);
    CHECK(service.dispatch(order.id()));
    CHECK(order.status() == OrderStatus::OutForDelivery);
    CHECK(assignment.status() == CourierAssignment::Status::OnTheWay);
    CHECK(service.complete(order.id()));
    CHECK(order.status() == OrderStatus::Completed);
    CHECK(assignment.status() == CourierAssignment::Status::Delivered);
    CHECK(courier.completedDeliveries() == 1);
    CHECK(courier.isAvailable());
    CHECK(service.activeAssignments() == 0);
    CHECK(!service.complete(999999));

    DeliveryOrder firstNew("First new", home);
    service.assign(firstNew, courier);
    DeliveryOrder duplicate("Duplicate", home);
    CHECK_THROWS_AS(service.assign(duplicate, courier), std::logic_error);
}
