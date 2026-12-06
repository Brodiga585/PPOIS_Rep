#include "test_framework.hpp"
#include "test_helpers.hpp"

#include "core/Money.hpp"
#include "exceptions/InsufficientStockException.hpp"
#include "inventory/StockItem.hpp"
#include "inventory/Supplier.hpp"
#include "inventory/SupplyItem.hpp"
#include "inventory/SupplyOrder.hpp"
#include "inventory/Warehouse.hpp"
#include "services/InventoryService.hpp"

#include <cmath>
#include <ctime>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

const std::time_t kNow = 1700000000;

Supplier makeSupplier(const std::string& name = "Farm Co",
                      const Money& minimumOrder = Money::fromRubles(100.0)) {
    return Supplier(name, "Ivan", "+7-900", test_helpers::address(),
                    {Supplier::Weekday::Monday, Supplier::Weekday::Thursday}, 4.5,
                    minimumOrder);
}

SupplyItem makeSupplyItem(const std::string& name = "Flour",
                          double quantity = 2.0,
                          double unitPrice = 50.0) {
    return SupplyItem(test_helpers::ingredient(name), quantity,
                      Money::fromRubles(unitPrice));
}

}  // namespace

TEST_CASE(stock_item_basics) {
    StockItem item(test_helpers::ingredient("Flour", Ingredient::Unit::Gram, 0.1, 3.6),
                   10.0, 2.0, 3.0, kNow + 86400);
    CHECK(item.name() == "Flour");
    CHECK(item.ingredient().name() == "Flour");
    CHECK(item.quantity() == 10.0);
    CHECK(item.reserved() == 2.0);
    CHECK(item.available() == 8.0);
    CHECK(item.minimumQuantity() == 3.0);
    CHECK(item.expiryDate() == kNow + 86400);
    CHECK(!item.isLow());
    CHECK(!item.isExpired(kNow));
    CHECK(item.isExpiringSoon(kNow, 2));
    CHECK(!item.isExpiringSoon(kNow, 0));
    CHECK(item.stockValue() == Money::fromRubles(1.0));
    CHECK(item.describe().find("Flour") != std::string::npos);

    item.replenish(5.0);
    CHECK(item.quantity() == 15.0);
    item.reserve(3.0);
    CHECK(item.reserved() == 5.0);
    item.release(1.0);
    CHECK(item.reserved() == 4.0);
    item.consume(5.0);
    CHECK(item.quantity() == 10.0);
    item.writeOff(1.0);
    CHECK(item.quantity() == 9.0);

    StockItem clamped(test_helpers::ingredient(), 10.0, 8.0, 0.0, 0);
    clamped.consume(5.0);
    CHECK(clamped.quantity() == 5.0);
    CHECK(clamped.reserved() == 5.0);

    StockItem low(test_helpers::ingredient("Low"), 2.0, 0.0, 2.0, 0);
    CHECK(low.isLow());
    CHECK(low.describe().find("low stock") != std::string::npos);

    StockItem expired(test_helpers::ingredient("Old"), 5.0, 0.0, 0.0, kNow - 1);
    CHECK(expired.isExpired(kNow));
    CHECK(!expired.isExpiringSoon(kNow, 5));
    CHECK(expired.describe().find("expires") != std::string::npos);

    StockItem noExpiry(test_helpers::ingredient("NoExpiry"), 5.0, 0.0, 0.0, 0);
    CHECK(!noExpiry.isExpired(kNow));
    CHECK(!noExpiry.isExpiringSoon(kNow, 5));
    CHECK(noExpiry.describe().find("expires") == std::string::npos);

    StockItem farExpiry(test_helpers::ingredient("Far"), 5.0, 0.0, 0.0, kNow + 86400 * 10);
    CHECK(!farExpiry.isExpiringSoon(kNow, 2));
    CHECK(!farExpiry.isExpiringSoon(kNow, -1));

    CHECK_THROWS_AS(item.replenish(0.0), std::invalid_argument);
    CHECK_THROWS_AS(item.replenish(-1.0), std::invalid_argument);
    CHECK_THROWS_AS(item.reserve(100.0), InsufficientStockException);
    CHECK_THROWS_AS(item.release(100.0), std::invalid_argument);
    CHECK_THROWS_AS(item.consume(100.0), InsufficientStockException);
    CHECK_THROWS_AS(item.writeOff(100.0), InsufficientStockException);
    CHECK_THROWS_AS(item.setMinimumQuantity(-1.0), std::invalid_argument);
    CHECK_THROWS_AS(item.setMinimumQuantity(std::nan("")), std::invalid_argument);
    item.setMinimumQuantity(1.0);
    CHECK(item.minimumQuantity() == 1.0);

    CHECK_THROWS_AS(StockItem(test_helpers::ingredient(), -1.0, 0.0, 0.0, 0),
                    std::invalid_argument);
    CHECK_THROWS_AS(StockItem(test_helpers::ingredient(), std::nan(""), 0.0, 0.0, 0),
                    std::invalid_argument);
    CHECK_THROWS_AS(StockItem(test_helpers::ingredient(), 10.0, -1.0, 0.0, 0),
                    std::invalid_argument);
    CHECK_THROWS_AS(StockItem(test_helpers::ingredient(), 10.0, 11.0, 0.0, 0),
                    std::invalid_argument);
    CHECK_THROWS_AS(StockItem(test_helpers::ingredient(), 10.0, 0.0, -1.0, 0),
                    std::invalid_argument);
}

TEST_CASE(supplier_basics) {
    const Supplier supplier = makeSupplier();
    CHECK(supplier.name() == "Farm Co");
    CHECK(supplier.contactPerson() == "Ivan");
    CHECK(supplier.phone() == "+7-900");
    CHECK(supplier.address().city() == "Moscow");
    CHECK(supplier.deliveryDays().size() == 2);
    CHECK(supplier.rating() == 4.5);
    CHECK(supplier.minimumOrder() == Money::fromRubles(100.0));
    CHECK(supplier.deliversOn(Supplier::Weekday::Monday));
    CHECK(!supplier.deliversOn(Supplier::Weekday::Friday));
    CHECK(supplier.meetsMinimum(Money::fromRubles(100.0)));
    CHECK(supplier.meetsMinimum(Money::fromRubles(200.0)));
    CHECK(!supplier.meetsMinimum(Money::fromRubles(99.0)));
    CHECK(supplier.weekdayLabel(Supplier::Weekday::Monday) == "Monday");
    CHECK(supplier.weekdayLabel(Supplier::Weekday::Tuesday) == "Tuesday");
    CHECK(supplier.weekdayLabel(Supplier::Weekday::Wednesday) == "Wednesday");
    CHECK(supplier.weekdayLabel(Supplier::Weekday::Thursday) == "Thursday");
    CHECK(supplier.weekdayLabel(Supplier::Weekday::Friday) == "Friday");
    CHECK(supplier.weekdayLabel(Supplier::Weekday::Saturday) == "Saturday");
    CHECK(supplier.weekdayLabel(Supplier::Weekday::Sunday) == "Sunday");
    CHECK(supplier.describe().find("Farm Co") != std::string::npos);

    CHECK_THROWS_AS(Supplier("", "Ivan", "+7", test_helpers::address(),
                             {Supplier::Weekday::Monday}, 4.0, Money()),
                    std::invalid_argument);
    CHECK_THROWS_AS(Supplier("S", "", "+7", test_helpers::address(),
                             {Supplier::Weekday::Monday}, 4.0, Money()),
                    std::invalid_argument);
    CHECK_THROWS_AS(Supplier("S", "Ivan", "", test_helpers::address(),
                             {Supplier::Weekday::Monday}, 4.0, Money()),
                    std::invalid_argument);
    CHECK_THROWS_AS(Supplier("S", "Ivan", "+7", test_helpers::address(), {}, 4.0,
                             Money()),
                    std::invalid_argument);
    CHECK_THROWS_AS(Supplier("S", "Ivan", "+7", test_helpers::address(),
                             {Supplier::Weekday::Monday}, -1.0, Money()),
                    std::invalid_argument);
    CHECK_THROWS_AS(Supplier("S", "Ivan", "+7", test_helpers::address(),
                             {Supplier::Weekday::Monday}, 6.0, Money()),
                    std::invalid_argument);
    CHECK_THROWS_AS(Supplier("S", "Ivan", "+7", test_helpers::address(),
                             {Supplier::Weekday::Monday}, 4.0, Money(-1)),
                    std::invalid_argument);
}

TEST_CASE(supply_item_basics) {
    const SupplyItem item = makeSupplyItem("Flour", 2.0, 50.0);
    CHECK(item.name() == "Flour");
    CHECK(item.ingredient().name() == "Flour");
    CHECK(item.quantity() == 2.0);
    CHECK(item.unitPrice() == Money::fromRubles(50.0));
    CHECK(item.total() == Money::fromRubles(100.0));
    CHECK(item.describe().find("Flour") != std::string::npos);

    CHECK_THROWS_AS(SupplyItem(test_helpers::ingredient(), 0.0, Money()),
                    std::invalid_argument);
    CHECK_THROWS_AS(SupplyItem(test_helpers::ingredient(), -1.0, Money()),
                    std::invalid_argument);
    CHECK_THROWS_AS(SupplyItem(test_helpers::ingredient(), std::nan(""), Money()),
                    std::invalid_argument);
    CHECK_THROWS_AS(SupplyItem(test_helpers::ingredient(), 1.0, Money(-1)),
                    std::invalid_argument);
}

TEST_CASE(supply_order_basics) {
    SupplyOrder order(makeSupplier(), kNow + 86400);
    CHECK(order.supplier().name() == "Farm Co");
    CHECK(order.items().empty());
    CHECK(order.status() == SupplyOrder::Status::Draft);
    CHECK(order.expectedDelivery() == kNow + 86400);
    CHECK(order.deliveredAt() == 0);
    CHECK(order.total() == Money());
    CHECK(order.itemCount() == 0);
    CHECK(order.isOpen());
    CHECK(order.statusLabel() == "Draft");
    CHECK(order.isLate(kNow + 86400 * 2));
    CHECK(order.describe().find("Draft") != std::string::npos);

    order.addItem(makeSupplyItem("Flour", 2.0, 50.0));
    order.addItem(makeSupplyItem("Cheese", 1.0, 60.0));
    CHECK(order.itemCount() == 2);
    CHECK(order.total() == Money::fromRubles(160.0));
    CHECK_THROWS_AS(order.addItem(makeSupplyItem("Flour", 1.0, 50.0)),
                    std::invalid_argument);
    CHECK(order.removeItem("Cheese"));
    CHECK(!order.removeItem("Cheese"));
    CHECK(order.itemCount() == 1);

    order.send();
    CHECK(order.status() == SupplyOrder::Status::Sent);
    CHECK(order.statusLabel() == "Sent");
    CHECK(order.isLate(kNow + 86400 * 2));
    CHECK(!order.isLate(kNow));
    CHECK_THROWS_AS(order.addItem(makeSupplyItem("Milk", 1.0, 50.0)),
                    std::logic_error);
    CHECK_THROWS_AS(order.removeItem("Flour"), std::logic_error);
    CHECK_THROWS_AS(order.send(), std::logic_error);

    order.confirm();
    CHECK(order.status() == SupplyOrder::Status::Confirmed);
    CHECK(order.statusLabel() == "Confirmed");
    CHECK_THROWS_AS(order.confirm(), std::logic_error);

    order.deliver(kNow + 100);
    CHECK(order.status() == SupplyOrder::Status::Delivered);
    CHECK(order.statusLabel() == "Delivered");
    CHECK(order.deliveredAt() == kNow + 100);
    CHECK(!order.isOpen());
    CHECK(!order.isLate(kNow + 86400 * 2));
    CHECK_THROWS_AS(order.cancel(), std::logic_error);
    CHECK_THROWS_AS(order.deliver(kNow), std::logic_error);

    SupplyOrder empty(makeSupplier(), kNow + 86400);
    CHECK_THROWS_AS(empty.send(), std::logic_error);
    CHECK_THROWS_AS(empty.confirm(), std::logic_error);
    CHECK_THROWS_AS(empty.deliver(kNow), std::logic_error);
    empty.cancel();
    CHECK(empty.status() == SupplyOrder::Status::Cancelled);
    CHECK(empty.statusLabel() == "Cancelled");
    CHECK_THROWS_AS(empty.cancel(), std::logic_error);

    SupplyOrder belowMinimum(makeSupplier("Min", Money::fromRubles(1000.0)),
                             kNow + 86400);
    belowMinimum.addItem(makeSupplyItem("Flour", 1.0, 10.0));
    CHECK_THROWS_AS(belowMinimum.send(), std::logic_error);
    CHECK(belowMinimum.status() == SupplyOrder::Status::Draft);

    SupplyOrder sentThenDelivered(makeSupplier(), kNow + 86400);
    sentThenDelivered.addItem(makeSupplyItem());
    sentThenDelivered.send();
    sentThenDelivered.deliver(kNow + 50);
    CHECK(sentThenDelivered.status() == SupplyOrder::Status::Delivered);

    CHECK_THROWS_AS(SupplyOrder(makeSupplier(), 0), std::invalid_argument);
    CHECK_THROWS_AS(SupplyOrder(makeSupplier(), -1), std::invalid_argument);
}

TEST_CASE(warehouse_basics) {
    Warehouse warehouse;
    CHECK(warehouse.empty());
    CHECK(warehouse.itemCount() == 0);
    CHECK(warehouse.find("Flour") == nullptr);
    CHECK(warehouse.lowStock().empty());
    CHECK(warehouse.expiringSoon(3).empty());
    CHECK(warehouse.totalValue() == Money());
    CHECK(warehouse.audit().find("Warehouse audit") != std::string::npos);

    StockItem& flour = warehouse.addStockItem(
        StockItem(test_helpers::ingredient("Flour"), 10.0, 0.0, 2.0, kNow + 86400));
    CHECK(warehouse.itemCount() == 1);
    CHECK(!warehouse.empty());
    CHECK(warehouse.find("Flour") == &flour);
    CHECK(warehouse.hasEnough("Flour", 10.0));
    CHECK(!warehouse.hasEnough("Flour", 11.0));
    CHECK(!warehouse.hasEnough("Missing", 1.0));
    CHECK(warehouse.totalValue() > Money());

    StockItem& replenished = warehouse.addStockItem(
        StockItem(test_helpers::ingredient("Flour"), 5.0, 0.0, 2.0, 0));
    CHECK(&replenished == &flour);
    CHECK(flour.quantity() == 15.0);

    warehouse.reserve("Flour", 5.0);
    CHECK(flour.reserved() == 5.0);
    warehouse.release("Flour", 2.0);
    CHECK(flour.reserved() == 3.0);
    warehouse.consume("Flour", 5.0);
    CHECK(flour.quantity() == 10.0);
    warehouse.writeOff("Flour", 1.0);
    CHECK(flour.quantity() == 9.0);

    CHECK_THROWS_AS(warehouse.reserve("Missing", 1.0), InsufficientStockException);
    CHECK_THROWS_AS(warehouse.release("Missing", 1.0), InsufficientStockException);
    CHECK_THROWS_AS(warehouse.consume("Missing", 1.0), InsufficientStockException);
    CHECK_THROWS_AS(warehouse.writeOff("Missing", 1.0), InsufficientStockException);

    SupplyOrder supply(makeSupplier(), kNow + 86400);
    supply.addItem(makeSupplyItem("Flour", 5.0, 10.0));
    supply.addItem(makeSupplyItem("Cheese", 3.0, 20.0));
    CHECK(warehouse.receiveSupply(supply) == 2);
    CHECK(warehouse.find("Flour")->quantity() == 14.0);
    CHECK(warehouse.find("Cheese")->quantity() == 3.0);

    StockItem& low = warehouse.addStockItem(
        StockItem(test_helpers::ingredient("Low"), 1.0, 0.0, 2.0, 0));
    CHECK(warehouse.lowStock().size() == 1);
    CHECK(warehouse.lowStock()[0]->name() == "Low");
    CHECK(low.isLow());

    StockItem& expiring = warehouse.addStockItem(
        StockItem(test_helpers::ingredient("Expiring"), 5.0, 0.0, 0.0,
                  std::time(nullptr) + 86400));
    CHECK(warehouse.expiringSoon(2).size() == 1);
    CHECK(warehouse.expiringSoon(2)[0]->name() == "Expiring");
    CHECK(expiring.isExpiringSoon(std::time(nullptr), 2));

    CHECK(warehouse.audit().find("Low") != std::string::npos);
    CHECK(warehouse.removeStockItem("Low"));
    CHECK(!warehouse.removeStockItem("Low"));
    CHECK(warehouse.itemCount() == 3);
    CHECK(warehouse.stock().size() == 3);

    const Warehouse& constWarehouse = warehouse;
    CHECK(constWarehouse.find("Flour") != nullptr);
    CHECK(constWarehouse.find("Missing") == nullptr);
}

TEST_CASE(inventory_service_basics) {
    InventoryService service;
    CHECK(service.warehouse().empty());
    const InventoryService& constService = service;
    CHECK(constService.warehouse().empty());
    CHECK(service.suppliers().empty());
    CHECK(service.findSupplier("Farm Co") == nullptr);
    CHECK(service.supplyOrders().empty());
    CHECK(service.stockValue() == Money());

    StockItem& stock = service.addStock(
        StockItem(test_helpers::ingredient("Flour"), 10.0, 0.0, 2.0, 0));
    CHECK(stock.name() == "Flour");
    CHECK(service.stockValue() > Money());

    service.ensureAvailable("Flour", 5.0);
    CHECK_THROWS_AS(service.ensureAvailable("Flour", 20.0),
                    InsufficientStockException);
    service.reserve("Flour", 2.0);
    service.release("Flour", 1.0);
    service.consume("Flour", 2.0);
    service.writeOff("Flour", 1.0);
    CHECK(service.warehouse().find("Flour")->quantity() == 7.0);

    service.addSupplier(makeSupplier());
    CHECK(service.suppliers().size() == 1);
    CHECK(service.findSupplier("Farm Co") != nullptr);
    CHECK(constService.findSupplier("Farm Co") != nullptr);
    CHECK_THROWS_AS(service.addSupplier(makeSupplier()), std::invalid_argument);
    CHECK_THROWS_AS(service.createSupplyOrder("Missing", kNow + 1),
                    std::invalid_argument);

    SupplyOrder& order = service.createSupplyOrder("Farm Co", kNow + 86400);
    CHECK(service.supplyOrders().size() == 1);
    order.addItem(makeSupplyItem("Flour", 5.0, 20.0));
    CHECK_THROWS_AS(service.receiveSupply(order), std::logic_error);
    order.send();
    CHECK(service.receiveSupply(order) == 1);
    CHECK(order.status() == SupplyOrder::Status::Delivered);
    CHECK(service.warehouse().find("Flour")->quantity() == 12.0);

    SupplyOrder& delivered = service.createSupplyOrder("Farm Co", kNow + 86400);
    delivered.addItem(makeSupplyItem("Cheese", 2.0, 60.0));
    delivered.send();
    delivered.deliver(kNow + 10);
    CHECK(service.receiveSupply(delivered) == 1);
    CHECK(service.warehouse().find("Cheese") != nullptr);

    SupplyOrder& cancelled = service.createSupplyOrder("Farm Co", kNow + 86400);
    cancelled.cancel();
    CHECK_THROWS_AS(service.receiveSupply(cancelled), std::logic_error);

    service.addStock(StockItem(test_helpers::ingredient("Low"), 1.0, 0.0, 2.0, 0));
    CHECK(service.lowStock().size() >= 1);
    service.addStock(StockItem(test_helpers::ingredient("Soon"), 5.0, 0.0, 0.0,
                               std::time(nullptr) + 86400));
    CHECK(service.expiringSoon(2).size() >= 1);
}
