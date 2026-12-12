#include "test_framework.hpp"
#include "test_helpers.hpp"

#include "core/Money.hpp"
#include "delivery/DeliveryZone.hpp"
#include "exceptions/EmptyOrderException.hpp"
#include "exceptions/InvalidOrderException.hpp"
#include "exceptions/MenuItemUnavailableException.hpp"
#include "exceptions/OrderNotFoundException.hpp"
#include "finance/OnlinePayment.hpp"
#include "finance/Payment.hpp"
#include "finance/PromoCode.hpp"
#include "ordering/DeliveryOrder.hpp"
#include "ordering/DineInOrder.hpp"
#include "ordering/KitchenQueue.hpp"
#include "ordering/KitchenTicket.hpp"
#include "ordering/Order.hpp"
#include "ordering/OrderItem.hpp"
#include "ordering/OrderStatus.hpp"
#include "ordering/TakeawayOrder.hpp"
#include "people/Courier.hpp"
#include "people/Waiter.hpp"
#include "services/OrderService.hpp"
#include "venue/Table.hpp"

#include <cmath>
#include <ctime>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

const std::time_t kNow = 1700000000;

PromoCode makePromo() {
    return PromoCode("PROMO", 10.0, Money(), kNow - 100, kNow + 1000);
}

}  // namespace

TEST_CASE(order_status_labels) {
    CHECK(orderStatusLabel(OrderStatus::Draft) == "Draft");
    CHECK(orderStatusLabel(OrderStatus::Placed) == "Placed");
    CHECK(orderStatusLabel(OrderStatus::Confirmed) == "Confirmed");
    CHECK(orderStatusLabel(OrderStatus::Preparing) == "Preparing");
    CHECK(orderStatusLabel(OrderStatus::Ready) == "Ready");
    CHECK(orderStatusLabel(OrderStatus::OutForDelivery) == "Out for delivery");
    CHECK(orderStatusLabel(OrderStatus::Completed) == "Completed");
    CHECK(orderStatusLabel(OrderStatus::Cancelled) == "Cancelled");

    CHECK(isFinalStatus(OrderStatus::Completed));
    CHECK(isFinalStatus(OrderStatus::Cancelled));
    CHECK(!isFinalStatus(OrderStatus::Ready));

    CHECK(isActiveStatus(OrderStatus::Placed));
    CHECK(isActiveStatus(OrderStatus::Preparing));
    CHECK(!isActiveStatus(OrderStatus::Draft));
    CHECK(!isActiveStatus(OrderStatus::Completed));
    CHECK(!isActiveStatus(OrderStatus::Cancelled));
}

TEST_CASE(order_item_basics) {
    auto cola = test_helpers::drink("Cola", 100.0);
    OrderItem item(*cola, 2, "cold");
    CHECK(item.menuItem() == cola.get());
    CHECK(item.name() == "Cola");
    CHECK(item.unitPrice() == Money::fromRubles(100.0));
    CHECK(item.quantity() == 2);
    CHECK(item.comment() == "cold");
    CHECK(item.lineTotal() == Money::fromRubles(200.0));
    CHECK(item.describe().find("cold") != std::string::npos);

    item.setQuantity(3);
    CHECK(item.quantity() == 3);
    item.setComment("");
    CHECK(item.comment().empty());
    CHECK(item.describe().find("cold") == std::string::npos);

    CHECK_THROWS_AS(item.setQuantity(0), std::invalid_argument);
    CHECK_THROWS_AS(item.setQuantity(-1), std::invalid_argument);
    CHECK_THROWS_AS(OrderItem(*cola, 0), std::invalid_argument);

    auto unavailable = test_helpers::drink("Hidden", 100.0, false);
    CHECK_THROWS_AS(OrderItem(*unavailable, 1), MenuItemUnavailableException);
}

TEST_CASE(order_basics) {
    auto cola = test_helpers::drink("Cola", 100.0);
    TakeawayOrder order("Alice");
    CHECK(order.customerName() == "Alice");
    CHECK(order.status() == OrderStatus::Draft);
    CHECK(order.items().empty());
    CHECK(order.itemCount() == 0);
    CHECK(order.comment().empty());
    CHECK(order.discount() == Money());
    CHECK(order.promoCode().empty());
    CHECK(order.orderType() == "Takeaway");
    CHECK(order.describe().find("Alice") != std::string::npos);
    CHECK_THROWS_AS(TakeawayOrder(""), std::invalid_argument);

    order.setComment("Ring the bell");
    CHECK(order.comment() == "Ring the bell");

    OrderItem& first = order.addItem(*cola, 1);
    CHECK(first.quantity() == 1);
    CHECK(order.itemCount() == 1);
    order.addItem(*cola, 2);
    CHECK(order.itemCount() == 1);
    CHECK(order.items()[0].quantity() == 3);
    order.addItem(*cola, 1, "no ice");
    CHECK(order.itemCount() == 1);
    CHECK(order.items()[0].quantity() == 4);
    order.addItem(OrderItem(*cola, 2));
    CHECK(order.itemCount() == 2);
    CHECK(order.subtotal() == Money::fromRubles(600.0));

    CHECK(order.removeItem("Cola"));
    CHECK(order.itemCount() == 1);
    CHECK(!order.removeItem("Missing"));
    order.clearItems();
    CHECK(order.items().empty());

    order.addItem(*cola, 1);
    order.applyPromoCode(makePromo(), kNow);
    CHECK(order.promoCode() == "PROMO");
    CHECK(order.discount() == Money::fromRubles(10.0));
    CHECK(order.discountedSubtotal() == Money::fromRubles(90.0));
    order.clearPromoCode();
    CHECK(order.promoCode().empty());
    CHECK(order.discount() == Money());

    order.clearItems();
    CHECK_THROWS_AS(order.applyPromoCode(makePromo(), kNow), EmptyOrderException);

    CHECK_THROWS_AS(order.setPayment(nullptr), std::invalid_argument);
    CHECK(!order.hasPayment());
    CHECK(!order.isPaid());
    CHECK(order.payment() == nullptr);

    CHECK_THROWS_AS(order.checkout(), EmptyOrderException);
    order.addItem(*cola, 1);
    CHECK_THROWS_AS(order.checkout(), InvalidOrderException);

    order.setPayment(std::make_unique<OnlinePayment>(order.total(), "PayFast", "acc"));
    CHECK(order.hasPayment());
    CHECK(order.payment() != nullptr);
    CHECK_THROWS_AS(order.setPayment(nullptr), std::invalid_argument);
    order.checkout();
    CHECK(order.status() == OrderStatus::Placed);
    CHECK(order.isPaid());
    CHECK_THROWS_AS(order.checkout(), InvalidOrderException);

    const Order& constOrder = order;
    CHECK(constOrder.payment() != nullptr);
}

TEST_CASE(order_lifecycle) {
    auto cola = test_helpers::drink("Cola", 100.0);

    TakeawayOrder placed("Bob");
    placed.addItem(*cola, 1);
    placed.place();
    CHECK(placed.status() == OrderStatus::Placed);
    CHECK_THROWS_AS(placed.place(), InvalidOrderException);
    CHECK_THROWS_AS(placed.addItem(*cola, 1), InvalidOrderException);
    CHECK_THROWS_AS(placed.removeItem("Cola"), InvalidOrderException);
    CHECK_THROWS_AS(placed.clearItems(), InvalidOrderException);
    CHECK_THROWS_AS(placed.applyPromoCode(makePromo(), kNow), InvalidOrderException);
    CHECK_THROWS_AS(placed.clearPromoCode(), InvalidOrderException);

    placed.confirm();
    CHECK(placed.status() == OrderStatus::Confirmed);
    CHECK_THROWS_AS(placed.confirm(), InvalidOrderException);
    placed.startPreparing();
    CHECK(placed.status() == OrderStatus::Preparing);
    CHECK_THROWS_AS(placed.startPreparing(), InvalidOrderException);
    placed.markReady();
    CHECK(placed.status() == OrderStatus::Ready);
    CHECK_THROWS_AS(placed.markReady(), InvalidOrderException);
    placed.dispatch();
    CHECK(placed.status() == OrderStatus::OutForDelivery);
    placed.complete();
    CHECK(placed.status() == OrderStatus::Completed);
    CHECK(placed.pickedUpAt() > 0);
    CHECK_THROWS_AS(placed.complete(), std::exception);

    TakeawayOrder emptyPlace("Empty");
    CHECK_THROWS_AS(emptyPlace.place(), EmptyOrderException);

    TakeawayOrder cancelDraft("Cancel");
    cancelDraft.cancel();
    CHECK(cancelDraft.status() == OrderStatus::Cancelled);
    CHECK_THROWS_AS(cancelDraft.cancel(), InvalidOrderException);

    TakeawayOrder cancelPaid("Refund");
    cancelPaid.addItem(*cola, 1);
    cancelPaid.setPayment(
        std::make_unique<OnlinePayment>(cancelPaid.total(), "PayFast", "acc"));
    cancelPaid.checkout();
    CHECK(cancelPaid.isPaid());
    cancelPaid.cancel();
    CHECK(cancelPaid.status() == OrderStatus::Cancelled);
    CHECK(cancelPaid.payment()->status() == PaymentStatus::Refunded);
}

TEST_CASE(dine_in_order_basics) {
    Table table(1, 4, "Window");
    Waiter waiter("Anna", "+7-900", "anna@example.com", Money::fromRubles(40000.0),
                  kNow);
    DineInOrder order("Alice", &table, 4, 0.1, &waiter);
    CHECK(order.table() == &table);
    CHECK(order.waiter() == &waiter);
    CHECK(order.guests() == 4);
    CHECK(order.serviceChargeRate() == 0.1);
    CHECK(order.orderType() == "Dine-in");
    CHECK(order.describe().find("4 guests") != std::string::npos);

    order.setTable(nullptr);
    CHECK(order.table() == nullptr);
    order.setWaiter(nullptr);
    CHECK(order.waiter() == nullptr);
    order.setGuests(2);
    CHECK(order.guests() == 2);
    CHECK(order.describe().find("unassigned") != std::string::npos);

    auto cola = test_helpers::drink("Cola", 100.0);
    order.addItem(*cola, 1);
    CHECK(order.extraFee() == Money::fromRubles(10.0));
    CHECK(order.total() == Money::fromRubles(110.0));

    CHECK_THROWS_AS(order.setGuests(0), std::invalid_argument);
    CHECK_THROWS_AS(DineInOrder("Bob", &table, 0), std::invalid_argument);
    CHECK_THROWS_AS(DineInOrder("Bob", &table, 2, -0.1), std::invalid_argument);
    CHECK_THROWS_AS(DineInOrder("Bob", &table, 2, 1.1), std::invalid_argument);
    CHECK_THROWS_AS(DineInOrder("Bob", &table, 2, std::nan("")), std::invalid_argument);
}

TEST_CASE(takeaway_order_basics) {
    TakeawayOrder order("Alice");
    CHECK(order.pickupCode().find("T-") == 0);
    CHECK(order.readyAt() == 0);
    CHECK(order.pickedUpAt() == 0);
    CHECK(order.packagingFee() == Money::fromRubles(30.0));
    CHECK(order.extraFee() == Money::fromRubles(30.0));
    CHECK(order.describe().find("pickup code") != std::string::npos);

    order.setReadyAt(kNow);
    CHECK(order.readyAt() == kNow);
    order.setPackagingFee(Money::fromRubles(50.0));
    CHECK(order.packagingFee() == Money::fromRubles(50.0));
    CHECK(order.extraFee() == Money::fromRubles(50.0));

    TakeawayOrder explicitCode("Bob", "CODE", kNow, Money::fromRubles(10.0));
    CHECK(explicitCode.pickupCode() == "CODE");
    CHECK(explicitCode.readyAt() == kNow);
    CHECK(explicitCode.packagingFee() == Money::fromRubles(10.0));

    CHECK_THROWS_AS(order.setReadyAt(-1), std::invalid_argument);
    CHECK_THROWS_AS(order.setPackagingFee(Money(-1)), std::invalid_argument);
    CHECK_THROWS_AS(TakeawayOrder("Bob", "C", -1), std::invalid_argument);
    CHECK_THROWS_AS(TakeawayOrder("Bob", "C", 0, Money(-1)), std::invalid_argument);
}

TEST_CASE(delivery_order_basics) {
    const Address home = test_helpers::address("Moscow", "Arbat", "12", "", "", 55.7520,
                                               37.5950);
    DeliveryOrder order("Alice", home, nullptr, kNow + 3600);
    CHECK(order.address().city() == "Moscow");
    CHECK(order.zone() == nullptr);
    CHECK(order.courier() == nullptr);
    CHECK(order.promisedTime() == kNow + 3600);
    CHECK(order.dispatchedAt() == 0);
    CHECK(order.deliveredAt() == 0);
    CHECK(order.deliveryFee() == Money::fromRubles(199.0));
    CHECK(order.estimatedMinutes() == 0);
    CHECK(order.extraFee() == Money::fromRubles(199.0));
    CHECK(!order.isLate(kNow));
    CHECK(order.isLate(kNow + 7200));
    CHECK(order.orderType() == "Delivery");
    CHECK(order.describe().find("unassigned") != std::string::npos);

    const DeliveryZone zone("Center", test_helpers::address(), 0.0, 10.0,
                            Money::fromRubles(99.0), Money::fromRubles(20.0), 20, 3.0);
    order.setZone(&zone);
    CHECK(order.zone() == &zone);
    CHECK(order.deliveryFee() > Money::fromRubles(99.0));
    CHECK(order.estimatedMinutes() >= 20);
    CHECK(order.extraFee() == order.deliveryFee());

    Courier courier("Igor", "+7-900", "igor@example.com", Money::fromRubles(40000.0),
                    kNow, Courier::Vehicle::Scooter);
    order.assignCourier(&courier);
    CHECK(order.courier() == &courier);
    CHECK(order.describe().find("assigned") != std::string::npos);
    order.clearCourier();
    CHECK(order.courier() == nullptr);

    order.setPromisedTime(kNow + 100);
    CHECK(order.promisedTime() == kNow + 100);
    CHECK_THROWS_AS(order.setPromisedTime(-1), std::invalid_argument);

    DeliveryOrder noPromise("Bob", home);
    CHECK(noPromise.promisedTime() == 0);
    CHECK(!noPromise.isLate(kNow + 10000));

    auto cola = test_helpers::drink("Cola", 100.0);
    DeliveryOrder ready("Ready", home);
    ready.addItem(*cola, 1);
    ready.place();
    ready.confirm();
    ready.startPreparing();
    ready.markReady();
    ready.dispatch();
    CHECK(ready.dispatchedAt() > 0);
    CHECK(ready.status() == OrderStatus::OutForDelivery);
    ready.complete();
    CHECK(ready.deliveredAt() > 0);
    CHECK(ready.status() == OrderStatus::Completed);

    DeliveryOrder notReady("NotReady", home);
    CHECK_THROWS_AS(notReady.complete(), InvalidOrderException);
    CHECK_THROWS_AS(DeliveryOrder("Bad", home, nullptr, -1), std::invalid_argument);
}

TEST_CASE(kitchen_ticket_basics) {
    TakeawayOrder order("Alice");
    KitchenTicket ticket(&order, nullptr, 2, 15);
    CHECK(ticket.order() == &order);
    CHECK(ticket.chef() == nullptr);
    CHECK(ticket.priority() == 2);
    CHECK(ticket.estimatedMinutes() == 15);
    CHECK(ticket.status() == KitchenTicket::Status::Queued);
    CHECK(!ticket.isActive());
    CHECK(ticket.createdAt() > 0);
    CHECK(ticket.startedAt() == 0);
    CHECK(ticket.completedAt() == 0);
    CHECK(ticket.statusLabel() == "Queued");
    CHECK(ticket.describe().find("Queued") != std::string::npos);
    CHECK(!ticket.isOverdue(kNow + 10000));

    ticket.start();
    CHECK(ticket.status() == KitchenTicket::Status::Cooking);
    CHECK(ticket.isActive());
    CHECK(ticket.startedAt() > 0);
    CHECK(ticket.statusLabel() == "Cooking");
    CHECK_THROWS_AS(ticket.start(), std::logic_error);
    CHECK(!ticket.isOverdue(ticket.startedAt() - 100));
    CHECK(ticket.isOverdue(ticket.startedAt() + 15 * 60 + 1));

    ticket.markReady();
    CHECK(ticket.status() == KitchenTicket::Status::Ready);
    CHECK(ticket.isActive());
    CHECK(ticket.completedAt() > 0);
    CHECK(ticket.statusLabel() == "Ready");
    CHECK_THROWS_AS(ticket.markReady(), std::logic_error);

    ticket.serve();
    CHECK(ticket.status() == KitchenTicket::Status::Served);
    CHECK(!ticket.isActive());
    CHECK(ticket.statusLabel() == "Served");
    CHECK_THROWS_AS(ticket.serve(), std::logic_error);

    CHECK_THROWS_AS(KitchenTicket(nullptr, nullptr, 0, 10), std::invalid_argument);
    CHECK_THROWS_AS(KitchenTicket(&order, nullptr, -1, 10), std::invalid_argument);
    CHECK_THROWS_AS(KitchenTicket(&order, nullptr, 0, 0), std::invalid_argument);
}

TEST_CASE(kitchen_queue_basics) {
    TakeawayOrder first("First");
    TakeawayOrder second("Second");
    TakeawayOrder third("Third");

    KitchenQueue queue;
    CHECK(queue.empty());
    CHECK(queue.size() == 0);
    CHECK(queue.queuedCount() == 0);
    CHECK(queue.next() == nullptr);
    CHECK(!queue.startNext());
    CHECK(!queue.serveNextReady());

    queue.enqueue(KitchenTicket(&first, nullptr, 1, 10));
    queue.enqueue(KitchenTicket(&second, nullptr, 3, 10));
    queue.enqueue(KitchenTicket(&third, nullptr, 3, 10));
    CHECK(!queue.empty());
    CHECK(queue.size() == 3);
    CHECK(queue.queuedCount() == 3);
    CHECK(queue.tickets().size() == 3);

    const KitchenQueue& constQueue = queue;
    CHECK(constQueue.next() != nullptr);
    CHECK(queue.next() != nullptr);
    CHECK(queue.next()->priority() == 3);

    CHECK(queue.startNext());
    CHECK(queue.queuedCount() == 2);
    CHECK(queue.next()->priority() == 3);
    CHECK(queue.startNext());
    CHECK(queue.startNext());
    CHECK(!queue.startNext());
    CHECK(queue.queuedCount() == 0);

    queue.tickets()[0].markReady();
    CHECK(queue.serveNextReady());
    CHECK(!queue.serveNextReady());
    CHECK(queue.tickets()[0].status() == KitchenTicket::Status::Served);

    queue.tickets()[1].markReady();
    CHECK(queue.serveNextReady());
    CHECK(!queue.serveNextReady());
}

TEST_CASE(order_service_basics) {
    OrderService service;
    CHECK(service.count() == 0);
    CHECK(service.orders().empty());
    CHECK(service.find(1) == nullptr);
    CHECK_THROWS_AS(service.require(1), OrderNotFoundException);

    Table table(1, 4, "Window");
    DineInOrder& dineIn = service.createDineIn("Alice", &table, 4, 0.1);
    CHECK(dineIn.orderType() == "Dine-in");
    DeliveryOrder& delivery = service.createDelivery("Bob", test_helpers::address());
    CHECK(delivery.orderType() == "Delivery");
    TakeawayOrder& takeaway = service.createTakeaway("Cara");
    CHECK(takeaway.orderType() == "Takeaway");
    CHECK(service.count() == 3);

    CHECK(service.find(dineIn.id()) == &dineIn);
    CHECK(service.find(999999) == nullptr);
    CHECK(&service.require(dineIn.id()) == &dineIn);
    const OrderService& constService = service;
    CHECK(constService.find(dineIn.id()) == &dineIn);
    CHECK(&constService.require(dineIn.id()) == &dineIn);
    CHECK_THROWS_AS(constService.require(999999), OrderNotFoundException);

    CHECK(service.remove(takeaway.id()));
    CHECK(!service.remove(takeaway.id()));
    CHECK(service.count() == 2);

    auto cola = test_helpers::drink("Cola", 100.0);
    dineIn.addItem(*cola, 1);
    dineIn.place();
    CHECK(service.byStatus(OrderStatus::Placed).size() == 1);
    CHECK(service.activeOrders().size() == 1);
    dineIn.confirm();
    dineIn.startPreparing();
    dineIn.markReady();
    dineIn.complete();
    CHECK(service.byStatus(OrderStatus::Completed).size() == 1);
    CHECK(service.activeOrders().empty());
    CHECK(service.completedRevenue() == dineIn.total());

    DeliveryOrder& cancelled = service.createDelivery("Dan", test_helpers::address());
    cancelled.cancel();
    CHECK(service.byStatus(OrderStatus::Cancelled).size() == 1);
    CHECK(service.completedRevenue() == dineIn.total());
}
