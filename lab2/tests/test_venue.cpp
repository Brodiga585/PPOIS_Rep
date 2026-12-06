#include "test_framework.hpp"
#include "test_helpers.hpp"

#include "core/Money.hpp"
#include "exceptions/ReservationConflictException.hpp"
#include "exceptions/TableNotAvailableException.hpp"
#include "people/Cashier.hpp"
#include "people/Employee.hpp"
#include "venue/Hall.hpp"
#include "venue/Reservation.hpp"
#include "venue/Shift.hpp"
#include "venue/Table.hpp"

#include <ctime>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

const std::time_t kStart = 1700000000;

}  // namespace

TEST_CASE(table_basics) {
    Table table(1, 4, "Window");
    CHECK(table.number() == 1);
    CHECK(table.capacity() == 4);
    CHECK(table.location() == "Window");
    CHECK(table.status() == Table::Status::Free);
    CHECK(table.seatedGuests() == 0);
    CHECK(table.isFree());
    CHECK(table.canSeat(4));
    CHECK(!table.canSeat(0));
    CHECK(!table.canSeat(5));
    CHECK(table.statusLabel() == "Free");
    CHECK(table.describe().find("Free") != std::string::npos);

    table.reserve();
    CHECK(table.status() == Table::Status::Reserved);
    CHECK(table.statusLabel() == "Reserved");
    CHECK(!table.isFree());
    CHECK_THROWS_AS(table.reserve(), std::logic_error);

    table.seat(3);
    CHECK(table.status() == Table::Status::Occupied);
    CHECK(table.seatedGuests() == 3);
    CHECK(table.statusLabel() == "Occupied");
    CHECK(table.describe().find("3 guests") != std::string::npos);
    CHECK_THROWS_AS(table.seat(1), std::logic_error);

    table.release();
    CHECK(table.isFree());
    CHECK(table.seatedGuests() == 0);
    CHECK_THROWS_AS(table.release(), std::logic_error);

    CHECK_THROWS_AS(Table(0, 4, "Window"), std::invalid_argument);
    CHECK_THROWS_AS(Table(1, 0, "Window"), std::invalid_argument);
    CHECK_THROWS_AS(Table(1, 4, ""), std::invalid_argument);
}

TEST_CASE(reservation_basics) {
    Table table(2, 4, "Main hall");
    Reservation reservation("Alice", "+7-900", &table, 4, kStart, 90);
    CHECK(reservation.customerName() == "Alice");
    CHECK(reservation.phone() == "+7-900");
    CHECK(reservation.table() == &table);
    CHECK(reservation.guests() == 4);
    CHECK(reservation.startTime() == kStart);
    CHECK(reservation.durationMinutes() == 90);
    CHECK(reservation.endTime() == kStart + 90 * 60);
    CHECK(reservation.status() == Reservation::Status::Booked);
    CHECK(reservation.isActive());
    CHECK(reservation.statusLabel() == "Booked");
    CHECK(reservation.describe().find("Alice") != std::string::npos);

    CHECK(reservation.overlaps(kStart, 30));
    CHECK(reservation.overlaps(kStart + 30 * 60, 30));
    CHECK(reservation.overlaps(kStart - 30 * 60, 60));
    CHECK(!reservation.overlaps(kStart + 90 * 60, 30));
    CHECK(!reservation.overlaps(kStart - 30 * 60, 30));
    CHECK(!reservation.overlaps(kStart, 0));
    CHECK(!reservation.overlaps(kStart, -1));

    reservation.seat();
    CHECK(reservation.status() == Reservation::Status::Seated);
    CHECK(reservation.statusLabel() == "Seated");
    CHECK(reservation.isActive());
    CHECK_THROWS_AS(reservation.seat(), std::logic_error);

    reservation.complete();
    CHECK(reservation.status() == Reservation::Status::Completed);
    CHECK(reservation.statusLabel() == "Completed");
    CHECK(!reservation.isActive());
    CHECK_THROWS_AS(reservation.complete(), std::logic_error);

    Reservation cancelled("Bob", "+7-901", &table, 2, kStart, 60);
    cancelled.cancel();
    CHECK(cancelled.status() == Reservation::Status::Cancelled);
    CHECK(cancelled.statusLabel() == "Cancelled");
    CHECK_THROWS_AS(cancelled.cancel(), std::logic_error);

    Reservation noShow("Cara", "+7-902", &table, 2, kStart, 60);
    noShow.markNoShow();
    CHECK(noShow.status() == Reservation::Status::NoShow);
    CHECK(noShow.statusLabel() == "No-show");
    CHECK_THROWS_AS(noShow.markNoShow(), std::logic_error);

    CHECK_THROWS_AS(Reservation("", "+7", &table, 2, kStart, 60),
                    std::invalid_argument);
    CHECK_THROWS_AS(Reservation("A", "", &table, 2, kStart, 60),
                    std::invalid_argument);
    CHECK_THROWS_AS(Reservation("A", "+7", nullptr, 2, kStart, 60),
                    std::invalid_argument);
    CHECK_THROWS_AS(Reservation("A", "+7", &table, 0, kStart, 60),
                    std::invalid_argument);
    CHECK_THROWS_AS(Reservation("A", "+7", &table, 5, kStart, 60),
                    std::invalid_argument);
    CHECK_THROWS_AS(Reservation("A", "+7", &table, 2, 0, 60),
                    std::invalid_argument);
    CHECK_THROWS_AS(Reservation("A", "+7", &table, 2, kStart, 0),
                    std::invalid_argument);
}

TEST_CASE(shift_basics) {
    Shift shift("Morning", kStart, 8 * 60);
    CHECK(shift.title() == "Morning");
    CHECK(shift.startsAt() == kStart);
    CHECK(shift.endsAt() == kStart + 8 * 60 * 60);
    CHECK(shift.durationMinutes() == 480);
    CHECK(shift.isOpen());
    CHECK(shift.employeeCount() == 0);
    CHECK(shift.covers(kStart));
    CHECK(shift.covers(kStart + 60));
    CHECK(!shift.covers(kStart - 1));
    CHECK(!shift.covers(shift.endsAt()));
    CHECK(shift.payrollCost() == Money());

    Cashier cashier("Olga", "+7-900", "olga@example.com", Money::fromRubles(48000.0),
                    kStart);
    Cashier second("Anna", "+7-901", "anna@example.com", Money::fromRubles(24000.0),
                   kStart);

    shift.addEmployee(&cashier);
    shift.addEmployee(&second);
    CHECK(shift.employeeCount() == 2);
    CHECK(shift.employees().size() == 2);
    CHECK(shift.payrollCost() == Money::fromRubles(216000.0));
    CHECK(shift.describe().find("Morning") != std::string::npos);
    CHECK_THROWS_AS(shift.addEmployee(&cashier), std::invalid_argument);
    CHECK_THROWS_AS(shift.addEmployee(nullptr), std::invalid_argument);

    CHECK(shift.removeEmployee(&cashier));
    CHECK(!shift.removeEmployee(&cashier));
    CHECK(shift.removeEmployee(nullptr) == false);
    CHECK(shift.employeeCount() == 1);

    shift.close();
    CHECK(!shift.isOpen());
    CHECK(!shift.covers(kStart));
    CHECK_THROWS_AS(shift.close(), std::logic_error);
    CHECK_THROWS_AS(shift.addEmployee(&cashier), std::logic_error);

    CHECK_THROWS_AS(Shift("", kStart, 60), std::invalid_argument);
    CHECK_THROWS_AS(Shift("S", 0, 60), std::invalid_argument);
    CHECK_THROWS_AS(Shift("S", kStart, 0), std::invalid_argument);
}

TEST_CASE(hall_basics) {
    Hall hall("Main hall", 12);
    CHECK(hall.name() == "Main hall");
    CHECK(hall.capacity() == 12);
    CHECK(hall.totalSeats() == 0);
    CHECK(hall.tableCount() == 0);
    CHECK(hall.empty());
    CHECK(hall.findTable(1) == nullptr);
    CHECK(hall.activeReservations().empty());
    CHECK(hall.describe().find("Main hall") != std::string::npos);

    Table& table1 = hall.addTable(1, 4, "Window");
    Table& table2 = hall.addTable(2, 6, "");
    CHECK(hall.totalSeats() == 10);
    CHECK(hall.tableCount() == 2);
    CHECK(!hall.empty());
    CHECK(table1.location() == "Window");
    CHECK(table2.location() == "Main hall");
    CHECK(hall.findTable(1) == &table1);
    CHECK(hall.findTable(99) == nullptr);
    CHECK_THROWS_AS(hall.addTable(1, 2, "Dup"), std::invalid_argument);
    CHECK_THROWS_AS(hall.addTable(3, 3, "Too big"), std::invalid_argument);

    CHECK(hall.freeTables(1).size() == 2);
    CHECK(hall.freeTables(5).size() == 1);
    CHECK(hall.freeTables(7).empty());
    CHECK_THROWS_AS(hall.freeTables(0), std::invalid_argument);

    Reservation& reservation = hall.book(1, "Alice", "+7-900", 4, kStart, 60);
    CHECK(hall.reservations().size() == 1);
    CHECK(hall.activeReservations().size() == 1);
    CHECK(hall.findReservation(reservation.id()) == &reservation);
    CHECK(hall.findReservation(999999) == nullptr);
    const Hall& constHall = hall;
    CHECK(constHall.findTable(1) == &table1);
    CHECK(constHall.findTable(99) == nullptr);
    CHECK(constHall.findReservation(reservation.id()) == &reservation);
    CHECK(constHall.findReservation(999999) == nullptr);
    CHECK(hall.describe().find("1 active reservations") != std::string::npos);
    CHECK_THROWS_AS(hall.book(1, "Bob", "+7-901", 4, kStart + 60, 60),
                    ReservationConflictException);

    CHECK_THROWS_AS(hall.book(99, "Bob", "+7-901", 2, kStart, 60),
                    std::invalid_argument);
    CHECK_THROWS_AS(hall.book(1, "Bob", "+7-901", 0, kStart, 60),
                    TableNotAvailableException);
    CHECK_THROWS_AS(hall.book(1, "Bob", "+7-901", 5, kStart, 60),
                    TableNotAvailableException);

    table1.seat(4);
    CHECK_THROWS_AS(hall.book(1, "Bob", "+7-901", 2, kStart, 60),
                    TableNotAvailableException);
    table1.release();

    CHECK_THROWS_AS(hall.removeTable(1), std::logic_error);

    CHECK(hall.cancelReservation(reservation.id()));
    CHECK_THROWS_AS(hall.cancelReservation(reservation.id()), std::logic_error);
    CHECK(!hall.cancelReservation(999999));
    CHECK(hall.activeReservations().empty());

    CHECK(hall.removeTable(1));
    CHECK(hall.removeTable(2));
    CHECK(!hall.removeTable(2));
    CHECK(hall.tableCount() == 0);

    CHECK_THROWS_AS(Hall("", 10), std::invalid_argument);
    CHECK_THROWS_AS(Hall("H", 0), std::invalid_argument);
}
