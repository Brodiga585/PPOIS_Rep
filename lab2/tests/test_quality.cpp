#include "test_framework.hpp"

#include "quality/Complaint.hpp"
#include "quality/Review.hpp"

#include <stdexcept>
#include <string>

TEST_CASE(review_basics) {
    Review review("Alice", 5, "Great", 42);
    CHECK(review.customerName() == "Alice");
    CHECK(review.rating() == 5);
    CHECK(review.comment() == "Great");
    CHECK(review.orderId() == 42);
    CHECK(review.isPositive());
    CHECK(!review.isNegative());
    CHECK(review.stars() == "*****");
    CHECK(review.describe().find("Alice") != std::string::npos);
    CHECK(review.describe().find("order #42") != std::string::npos);
    CHECK(review.describe().find("Great") != std::string::npos);

    review.setComment("Changed");
    CHECK(review.comment() == "Changed");

    Review neutral("Bob", 3);
    CHECK(!neutral.isPositive());
    CHECK(!neutral.isNegative());
    CHECK(neutral.stars() == "***--");
    CHECK(neutral.describe().find("order #") == std::string::npos);
    CHECK(neutral.describe().find(":") == std::string::npos);

    Review negative("Cara", 1, "Bad");
    CHECK(!negative.isPositive());
    CHECK(negative.isNegative());
    CHECK(negative.stars() == "*----");

    Review positive("Dan", 4);
    CHECK(positive.isPositive());
    CHECK(!positive.isNegative());

    CHECK_THROWS_AS(Review("", 5), std::invalid_argument);
    CHECK_THROWS_AS(Review("Alice", 0), std::invalid_argument);
    CHECK_THROWS_AS(Review("Alice", 6), std::invalid_argument);
}

TEST_CASE(complaint_basics) {
    Complaint complaint("Alice", Complaint::Category::Delivery, "Late", 42);
    CHECK(complaint.customerName() == "Alice");
    CHECK(complaint.category() == Complaint::Category::Delivery);
    CHECK(complaint.description() == "Late");
    CHECK(complaint.orderId() == 42);
    CHECK(complaint.status() == Complaint::Status::Open);
    CHECK(complaint.resolution().empty());
    CHECK(complaint.resolvedAt() == 0);
    CHECK(complaint.isOpen());
    CHECK(complaint.categoryLabel() == "Delivery");
    CHECK(complaint.statusLabel() == "Open");
    CHECK(complaint.describe().find("Alice") != std::string::npos);

    complaint.markInReview();
    CHECK(complaint.status() == Complaint::Status::InReview);
    CHECK(complaint.statusLabel() == "In review");
    CHECK(complaint.isOpen());
    CHECK_THROWS_AS(complaint.markInReview(), std::logic_error);

    complaint.resolve("Coupon issued");
    CHECK(complaint.status() == Complaint::Status::Resolved);
    CHECK(complaint.statusLabel() == "Resolved");
    CHECK(complaint.resolution() == "Coupon issued");
    CHECK(complaint.resolvedAt() > 0);
    CHECK(!complaint.isOpen());
    CHECK(complaint.describe().find("Coupon issued") != std::string::npos);
    CHECK_THROWS_AS(complaint.resolve("Again"), std::logic_error);
    CHECK_THROWS_AS(complaint.reject("No"), std::logic_error);

    Complaint openResolve("Bob", Complaint::Category::Food, "Cold");
    openResolve.resolve("Replaced");
    CHECK(openResolve.status() == Complaint::Status::Resolved);

    Complaint rejected("Cara", Complaint::Category::Service, "Rude");
    rejected.reject("Not confirmed");
    CHECK(rejected.status() == Complaint::Status::Rejected);
    CHECK(rejected.statusLabel() == "Rejected");
    CHECK(rejected.resolution() == "Not confirmed");
    CHECK(!rejected.isOpen());

    Complaint openReject("Dan", Complaint::Category::Payment, "Wrong charge");
    openReject.reject("Refunded");
    CHECK(openReject.status() == Complaint::Status::Rejected);

    Complaint emptyResolve("Eve", Complaint::Category::Other, "Other");
    CHECK_THROWS_AS(emptyResolve.resolve(""), std::invalid_argument);
    CHECK_THROWS_AS(emptyResolve.reject(""), std::invalid_argument);

    CHECK(complaint.categoryLabel() == "Delivery");
    CHECK(Complaint("X", Complaint::Category::Food, "d").categoryLabel() == "Food");
    CHECK(Complaint("X", Complaint::Category::Service, "d").categoryLabel() == "Service");
    CHECK(Complaint("X", Complaint::Category::Payment, "d").categoryLabel() == "Payment");
    CHECK(Complaint("X", Complaint::Category::Other, "d").categoryLabel() == "Other");

    CHECK_THROWS_AS(Complaint("", Complaint::Category::Food, "d"),
                    std::invalid_argument);
    CHECK_THROWS_AS(Complaint("Alice", Complaint::Category::Food, ""),
                    std::invalid_argument);
}
