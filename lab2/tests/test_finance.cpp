#include "test_framework.hpp"
#include "test_helpers.hpp"

#include "core/Money.hpp"
#include "exceptions/InsufficientFundsException.hpp"
#include "exceptions/InvalidOrderException.hpp"
#include "exceptions/InvalidPromoCodeException.hpp"
#include "exceptions/PaymentFailedException.hpp"
#include "finance/CardPayment.hpp"
#include "finance/CashPayment.hpp"
#include "finance/LoyaltyAccount.hpp"
#include "finance/OnlinePayment.hpp"
#include "finance/Payment.hpp"
#include "finance/PromoCode.hpp"
#include "finance/Receipt.hpp"
#include "ordering/TakeawayOrder.hpp"
#include "people/Cashier.hpp"
#include "services/PaymentService.hpp"

#include <cmath>
#include <ctime>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

const std::time_t kNow = 1700000000;

Cashier makeCashier() {
    return Cashier("Olga", "+7-900", "olga@example.com", Money::fromRubles(50000.0),
                   kNow);
}

}  // namespace

TEST_CASE(payment_status_labels) {
    CHECK(paymentStatusLabel(PaymentStatus::Pending) == "Pending");
    CHECK(paymentStatusLabel(PaymentStatus::Completed) == "Completed");
    CHECK(paymentStatusLabel(PaymentStatus::Refunded) == "Refunded");
    CHECK(paymentStatusLabel(PaymentStatus::Failed) == "Failed");
}

TEST_CASE(card_payment_basics) {
    CardPayment card(Money::fromRubles(100.0), "4111111111111111", "ALICE", 12, 2030);
    CHECK(card.amount() == Money::fromRubles(100.0));
    CHECK(card.status() == PaymentStatus::Pending);
    CHECK(!card.isCompleted());
    CHECK(card.holder() == "ALICE");
    CHECK(card.maskedNumber() == "**** **** **** 1111");
    CHECK(card.expiryMonth() == 12);
    CHECK(card.expiryYear() == 2030);
    CHECK(card.isApproved());
    CHECK(card.method() == "Card");
    CHECK(card.describe().find("Card") != std::string::npos);

    card.setApproved(false);
    CHECK(!card.isApproved());
    CHECK_THROWS_AS(card.pay(), PaymentFailedException);
    CHECK(card.status() == PaymentStatus::Failed);
    CHECK_THROWS_AS(card.pay(), PaymentFailedException);
    CHECK_THROWS_AS(card.refund(), PaymentFailedException);

    CardPayment approved(Money::fromRubles(100.0), "4111111111111111", "ALICE", 12, 2030);
    approved.pay();
    CHECK(approved.isCompleted());
    CHECK(approved.status() == PaymentStatus::Completed);
    CHECK_THROWS_AS(approved.pay(), PaymentFailedException);
    approved.refund();
    CHECK(approved.status() == PaymentStatus::Refunded);
    CHECK_THROWS_AS(approved.refund(), PaymentFailedException);

    CHECK_THROWS_AS(CardPayment(Money(), "123", "ALICE", 12, 2030),
                    std::invalid_argument);
    CHECK_THROWS_AS(CardPayment(Money(), "411111111111111X", "ALICE", 12, 2030),
                    std::invalid_argument);
    CHECK_THROWS_AS(CardPayment(Money(), "4111111111111111", "", 12, 2030),
                    std::invalid_argument);
    CHECK_THROWS_AS(CardPayment(Money(), "4111111111111111", "ALICE", 0, 2030),
                    std::invalid_argument);
    CHECK_THROWS_AS(CardPayment(Money(), "4111111111111111", "ALICE", 13, 2030),
                    std::invalid_argument);
    CHECK_THROWS_AS(CardPayment(Money(), "4111111111111111", "ALICE", 12, 1999),
                    std::invalid_argument);
    CHECK_THROWS_AS(CardPayment(Money(), "4111111111111111", "ALICE", 12, 2101),
                    std::invalid_argument);
    CHECK_THROWS_AS(CardPayment(Money(-1), "4111111111111111", "ALICE", 12, 2030),
                    std::invalid_argument);
}

TEST_CASE(cash_payment_basics) {
    CashPayment cash(Money::fromRubles(100.0), Money::fromRubles(200.0));
    CHECK(cash.amount() == Money::fromRubles(100.0));
    CHECK(cash.tendered() == Money::fromRubles(200.0));
    CHECK(cash.method() == "Cash");
    CHECK(cash.status() == PaymentStatus::Pending);
    CHECK_THROWS_AS(cash.change(), std::logic_error);

    cash.pay();
    CHECK(cash.isCompleted());
    CHECK(cash.change() == Money::fromRubles(100.0));
    CHECK_THROWS_AS(cash.pay(), PaymentFailedException);
    cash.refund();
    CHECK(cash.status() == PaymentStatus::Refunded);
    CHECK(cash.change() == Money::fromRubles(100.0));

    CashPayment insufficient(Money::fromRubles(100.0), Money::fromRubles(50.0));
    CHECK_THROWS_AS(insufficient.pay(), InsufficientFundsException);
    CHECK(insufficient.status() == PaymentStatus::Pending);

    CHECK_THROWS_AS(CashPayment(Money::fromRubles(100.0), Money(-1)),
                    std::invalid_argument);
    CHECK_THROWS_AS(CashPayment(Money(-1), Money::fromRubles(100.0)),
                    std::invalid_argument);
}

TEST_CASE(online_payment_basics) {
    OnlinePayment online(Money::fromRubles(100.0), "PayFast", "alice@example.com");
    CHECK(online.amount() == Money::fromRubles(100.0));
    CHECK(online.provider() == "PayFast");
    CHECK(online.account() == "alice@example.com");
    CHECK(online.transactionId().empty());
    CHECK(online.isConfirmed());
    CHECK(online.method() == "Online");
    CHECK(online.status() == PaymentStatus::Pending);

    online.setConfirmed(false);
    CHECK(!online.isConfirmed());
    CHECK_THROWS_AS(online.pay(), PaymentFailedException);
    CHECK(online.status() == PaymentStatus::Failed);
    CHECK_THROWS_AS(online.pay(), PaymentFailedException);

    OnlinePayment confirmed(Money::fromRubles(100.0), "PayFast", "alice@example.com");
    confirmed.pay();
    CHECK(confirmed.isCompleted());
    CHECK(confirmed.transactionId().find("PayFast-") == 0);
    CHECK(confirmed.describe().find("Online") != std::string::npos);
    confirmed.refund();
    CHECK(confirmed.status() == PaymentStatus::Refunded);

    CHECK_THROWS_AS(OnlinePayment(Money(), "", "account"), std::invalid_argument);
    CHECK_THROWS_AS(OnlinePayment(Money(), "PayFast", ""), std::invalid_argument);
    CHECK_THROWS_AS(OnlinePayment(Money(-1), "PayFast", "account"),
                    std::invalid_argument);
}

TEST_CASE(loyalty_account_basics) {
    LoyaltyAccount account("Alice", 10);
    CHECK(account.customerName() == "Alice");
    CHECK(account.points() == 10);
    CHECK(account.tier() == LoyaltyAccount::Tier::Bronze);
    CHECK(account.totalSpent() == Money());
    CHECK(account.bonusMultiplier() == 1.0);
    CHECK(account.describe().find("Bronze") != std::string::npos);

    account.earn(Money::fromRubles(100.0));
    CHECK(account.points() == 20);
    CHECK(account.totalSpent() == Money::fromRubles(100.0));

    CHECK_THROWS_AS(account.earn(Money(-1)), std::invalid_argument);
    CHECK_THROWS_AS(account.redeem(0), std::invalid_argument);
    CHECK_THROWS_AS(account.redeem(-1), std::invalid_argument);
    CHECK_THROWS_AS(account.redeem(1000), InsufficientFundsException);

    CHECK(account.valueOfPoints(0) == Money());
    CHECK(account.valueOfPoints(10) == Money::fromRubles(5.0));
    CHECK_THROWS_AS(account.valueOfPoints(-1), std::invalid_argument);

    CHECK(account.redeem(5) == Money::fromRubles(2.5));
    CHECK(account.points() == 15);

    account.earn(Money::fromRubles(4900.0));
    CHECK(account.tier() == LoyaltyAccount::Tier::Silver);
    CHECK(account.bonusMultiplier() == 1.25);

    account.earn(Money::fromRubles(15000.0));
    CHECK(account.tier() == LoyaltyAccount::Tier::Gold);
    CHECK(account.bonusMultiplier() == 1.5);

    account.earn(Money::fromRubles(30000.0));
    CHECK(account.tier() == LoyaltyAccount::Tier::Platinum);
    CHECK(account.bonusMultiplier() == 2.0);

    CHECK(LoyaltyAccount::tierLabel(LoyaltyAccount::Tier::Bronze) == "Bronze");
    CHECK(LoyaltyAccount::tierLabel(LoyaltyAccount::Tier::Silver) == "Silver");
    CHECK(LoyaltyAccount::tierLabel(LoyaltyAccount::Tier::Gold) == "Gold");
    CHECK(LoyaltyAccount::tierLabel(LoyaltyAccount::Tier::Platinum) == "Platinum");

    CHECK(LoyaltyAccount::tierForSpending(Money::fromRubles(4999.0)) ==
          LoyaltyAccount::Tier::Bronze);
    CHECK(LoyaltyAccount::tierForSpending(Money::fromRubles(5000.0)) ==
          LoyaltyAccount::Tier::Silver);
    CHECK(LoyaltyAccount::tierForSpending(Money::fromRubles(19999.0)) ==
          LoyaltyAccount::Tier::Silver);
    CHECK(LoyaltyAccount::tierForSpending(Money::fromRubles(20000.0)) ==
          LoyaltyAccount::Tier::Gold);
    CHECK(LoyaltyAccount::tierForSpending(Money::fromRubles(49999.0)) ==
          LoyaltyAccount::Tier::Gold);
    CHECK(LoyaltyAccount::tierForSpending(Money::fromRubles(50000.0)) ==
          LoyaltyAccount::Tier::Platinum);

    CHECK_THROWS_AS(LoyaltyAccount("", 0), std::invalid_argument);
    CHECK_THROWS_AS(LoyaltyAccount("Alice", -1), std::invalid_argument);
}

TEST_CASE(promo_code_basics) {
    PromoCode promo("WELCOME", 10.0, Money::fromRubles(300.0), kNow, kNow + 1000, 2);
    CHECK(promo.code() == "WELCOME");
    CHECK(promo.discountPercent() == 10.0);
    CHECK(promo.minimumOrder() == Money::fromRubles(300.0));
    CHECK(promo.validFrom() == kNow);
    CHECK(promo.validUntil() == kNow + 1000);
    CHECK(promo.maxUses() == 2);
    CHECK(promo.usedCount() == 0);
    CHECK(promo.remainingUses() == 2);
    CHECK(promo.isActive());

    CHECK(promo.isValidFor(Money::fromRubles(500.0), kNow));
    CHECK(!promo.isValidFor(Money::fromRubles(200.0), kNow));
    CHECK(!promo.isValidFor(Money::fromRubles(500.0), kNow - 1));
    CHECK(!promo.isValidFor(Money::fromRubles(500.0), kNow + 1001));

    promo.setActive(false);
    CHECK(!promo.isActive());
    CHECK(!promo.isValidFor(Money::fromRubles(500.0), kNow));
    CHECK_THROWS_AS(promo.validate(Money::fromRubles(500.0), kNow),
                    InvalidPromoCodeException);
    promo.setActive(true);

    CHECK(promo.discountFor(Money::fromRubles(500.0), kNow) ==
          Money::fromRubles(50.0));
    CHECK(promo.redeem(Money::fromRubles(500.0), kNow) ==
          Money::fromRubles(50.0));
    CHECK(promo.usedCount() == 1);
    CHECK(promo.remainingUses() == 1);
    promo.redeem(Money::fromRubles(500.0), kNow);
    CHECK(promo.usedCount() == 2);
    CHECK(!promo.isValidFor(Money::fromRubles(500.0), kNow));
    CHECK_THROWS_AS(promo.validate(Money::fromRubles(500.0), kNow),
                    InvalidPromoCodeException);

    PromoCode unlimited("UNLIMITED", 5.0, Money(), kNow, kNow + 1000, 0);
    CHECK(unlimited.remainingUses() == -1);
    CHECK(unlimited.isValidFor(Money(), kNow));
    unlimited.redeem(Money(), kNow);
    CHECK(unlimited.usedCount() == 1);
    CHECK(unlimited.isValidFor(Money(), kNow));

    CHECK_THROWS_AS(PromoCode("", 10.0, Money(), kNow, kNow + 1),
                    std::invalid_argument);
    CHECK_THROWS_AS(PromoCode("P", 0.0, Money(), kNow, kNow + 1),
                    std::invalid_argument);
    CHECK_THROWS_AS(PromoCode("P", -1.0, Money(), kNow, kNow + 1),
                    std::invalid_argument);
    CHECK_THROWS_AS(PromoCode("P", 101.0, Money(), kNow, kNow + 1),
                    std::invalid_argument);
    CHECK_THROWS_AS(PromoCode("P", std::nan(""), Money(), kNow, kNow + 1),
                    std::invalid_argument);
    CHECK_THROWS_AS(PromoCode("P", 10.0, Money(-1), kNow, kNow + 1),
                    std::invalid_argument);
    CHECK_THROWS_AS(PromoCode("P", 10.0, Money(), 0, kNow + 1),
                    std::invalid_argument);
    CHECK_THROWS_AS(PromoCode("P", 10.0, Money(), kNow, kNow),
                    std::invalid_argument);
    CHECK_THROWS_AS(PromoCode("P", 10.0, Money(), kNow, kNow + 1, -1),
                    std::invalid_argument);
    CHECK_THROWS_AS(promo.validate(Money::fromRubles(500.0), kNow - 1),
                    InvalidPromoCodeException);
    CHECK_THROWS_AS(promo.validate(Money::fromRubles(100.0), kNow),
                    InvalidPromoCodeException);
}

TEST_CASE(receipt_basics) {
    Receipt receipt("ORD-1", 0.2);
    CHECK(receipt.orderNumber() == "ORD-1");
    CHECK(receipt.taxRate() == 0.2);
    CHECK(receipt.lines().empty());
    CHECK(receipt.subtotal() == Money());
    CHECK(receipt.discount() == Money());
    CHECK(receipt.tip() == Money());
    CHECK(receipt.paymentMethod().empty());
    CHECK(receipt.total() == Money());

    receipt.addLine("Pizza", 2, Money::fromRubles(100.0));
    receipt.addLine("Drink", 1, Money::fromRubles(50.0));
    CHECK(receipt.lines().size() == 2);
    CHECK(receipt.lines()[0].lineTotal() == Money::fromRubles(200.0));
    CHECK(receipt.lines()[0].describe().find("Pizza") != std::string::npos);
    CHECK(receipt.subtotal() == Money::fromRubles(250.0));
    CHECK(receipt.tax() == Money::fromRubles(50.0));
    CHECK(receipt.total() == Money::fromRubles(300.0));

    receipt.setDiscount(Money::fromRubles(50.0));
    CHECK(receipt.discount() == Money::fromRubles(50.0));
    CHECK(receipt.tax() == Money::fromRubles(40.0));
    receipt.setTip(Money::fromRubles(10.0));
    CHECK(receipt.tip() == Money::fromRubles(10.0));
    CHECK(receipt.total() == Money::fromRubles(250.0));
    receipt.setPaymentMethod("Cash");
    CHECK(receipt.paymentMethod() == "Cash");

    const std::string formatted = receipt.format();
    CHECK(formatted.find("Receipt for order ORD-1") != std::string::npos);
    CHECK(formatted.find("Discount") != std::string::npos);
    CHECK(formatted.find("Tip") != std::string::npos);
    CHECK(formatted.find("Paid by: Cash") != std::string::npos);

    Receipt plain("ORD-2", 0.0);
    plain.addLine("Water", 1, Money::fromRubles(50.0));
    const std::string plainText = plain.format();
    CHECK(plainText.find("Discount") == std::string::npos);
    CHECK(plainText.find("Tip") == std::string::npos);
    CHECK(plainText.find("Paid by") == std::string::npos);

    CHECK_THROWS_AS(Receipt("", 0.2), std::invalid_argument);
    CHECK_THROWS_AS(Receipt("ORD", -0.1), std::invalid_argument);
    CHECK_THROWS_AS(Receipt("ORD", 1.1), std::invalid_argument);
    CHECK_THROWS_AS(Receipt("ORD", std::nan("")), std::invalid_argument);
    CHECK_THROWS_AS(plain.addLine("", 1, Money()), std::invalid_argument);
    CHECK_THROWS_AS(plain.addLine("Line", 0, Money()), std::invalid_argument);
    CHECK_THROWS_AS(plain.addLine("Line", 1, Money(-1)), std::invalid_argument);
    CHECK_THROWS_AS(plain.setDiscount(Money(-1)), std::invalid_argument);
    CHECK_THROWS_AS(plain.setDiscount(Money::fromRubles(100.0)),
                    std::invalid_argument);
    CHECK_THROWS_AS(plain.setTip(Money(-1)), std::invalid_argument);
    CHECK_THROWS_AS(plain.setPaymentMethod(""), std::invalid_argument);
}

TEST_CASE(payment_service_basics) {
    PaymentService service;
    CHECK(service.revenue() == Money());
    CHECK(service.paymentsCount() == 0);
    CHECK(service.refundsCount() == 0);
    CHECK(service.cashier() == nullptr);

    Cashier cashier = makeCashier();
    service.setCashier(&cashier);
    CHECK(service.cashier() == &cashier);

    TakeawayOrder order("Alice", "T-1");
    order.addItem(*test_helpers::drink("Cola", 100.0), 1);
    CHECK_THROWS_AS(service.checkout(order, nullptr), std::invalid_argument);
    CHECK_THROWS_AS(
        service.checkout(order, std::make_unique<CashPayment>(Money::fromRubles(1.0),
                                                              Money::fromRubles(1.0))),
        InvalidOrderException);

    CHECK_THROWS_AS(service.refund(order), PaymentFailedException);

    service.checkout(order, std::make_unique<CashPayment>(order.total(),
                                                          Money::fromRubles(200.0)));
    CHECK(order.status() == OrderStatus::Placed);
    CHECK(order.isPaid());
    CHECK(service.revenue() == order.total());
    CHECK(service.paymentsCount() == 1);
    CHECK(cashier.processedOrders() == 1);
    CHECK(cashier.collected() == order.total());

    service.refund(order);
    CHECK(service.revenue() == Money());
    CHECK(service.refundsCount() == 1);
    CHECK(cashier.collected() == Money());
    CHECK_THROWS_AS(service.refund(order), PaymentFailedException);

    PaymentService noCashier;
    TakeawayOrder second("Bob", "T-2");
    second.addItem(*test_helpers::drink("Water", 50.0), 1);
    noCashier.checkout(second, std::make_unique<CashPayment>(second.total(),
                                                             Money::fromRubles(100.0)));
    CHECK(noCashier.revenue() == second.total());
    noCashier.refund(second);
    CHECK(noCashier.revenue() == Money());
    CHECK(noCashier.refundsCount() == 1);
}
