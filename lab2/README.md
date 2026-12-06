# Пиццерия — объектно-ориентированный проект на C++

[![Lab 2 CI/CD](https://github.com/Brodiga585/university/actions/workflows/lab2.yml/badge.svg?branch=main)](https://github.com/Brodiga585/university/actions/workflows/lab2.yml)

Учебный проект по объектно-ориентированному программированию: информационная
система пиццерии, которая объединяет меню и рецепты, оформление и сопровождение
заказов, работу кухни, доставку, складской учёт, персонал, платежи, отзывы и
жалобы. В проекте есть консольное демонстрационное приложение и набор модульных
тестов.

## Содержание

- [Возможности](#возможности)
- [Архитектура](#архитектура)
- [Модель предметной области](#модель-предметной-области)
- [Исключения](#исключения)
- [Итоговая статистика](#итоговая-статистика)
- [Сборка и запуск](#сборка-и-запуск)
- [Тестирование и покрытие](#тестирование-и-покрытие)
- [CI/CD](#cicd)
- [Структура проекта](#структура-проекта)
- [Технологии](#технологии)

## Возможности

- **Меню и каталог** — категории, пиццы, напитки, размеры, тесто, соусы,
  топпинги, рецепты и расчёт себестоимости/калорийности.
- **Заказы** — заказы в зале, на вынос и с доставкой, промокоды, скидки,
  статусы, оплата и печать чека.
- **Кухня** — очередь кухонных тикетов, приоритеты, назначение поваров,
  приготовление и выдача блюд.
- **Доставка** — зоны доставки, стоимость и время поездки, назначение курьеров,
  контроль опозданий.
- **Склад** — остатки, резервирование, списание, сроки годности, поставщики и
  заказы на поставку.
- **Персонал и клиенты** — сотрудники разных ролей, смены, клиенты, программа
  лояльности.
- **Качество** — отзывы, жалобы и сводная панель показателей пиццерии.
- **Консольный интерфейс** — просмотр меню, поиск блюд и демонстрация сценариев.

## Архитектура

Код разделён на предметные модули. Заголовочные файлы находятся в
`lab2/include/<модуль>/`, реализации — в `lab2/src/<модуль>/`.

| Модуль | Назначение |
| --- | --- |
| `catalog` | Меню, категории, блюда, пиццы, рецепты, ингредиенты, соусы, топпинги |
| `core` | Базовые примитивы: `Entity`, `Money`, `Address` |
| `people` | Клиенты и сотрудники: повар, официант, кассир, курьер |
| `ordering` | Заказы, позиции заказа, кухонные тикеты и очередь |
| `venue` | Зал, столы, бронирования, смены |
| `inventory` | Склад, остатки, поставщики, поставки |
| `delivery` | Зоны доставки, маршруты, назначения курьеров |
| `finance` | Платежи, промокоды, чеки, программа лояльности |
| `quality` | Отзывы и жалобы |
| `services` | Сервисы предметной области и фасад `Pizzeria` |
| `cli` | Консольный интерфейс |
| `exceptions` | Иерархия исключений |

## Модель предметной области

Формат строки: `Класс | число полей | число методов | связанные классы`.

Соглашения подсчёта:

- **Поля** — собственные нестатические поля класса (унаследованные не
  учитываются).
- **Методы** — публичные методы, включая конструкторы и геттеры; деструкторы,
  copy/move-конструкторы и операторы присваивания не учитываются.
- **Ассоциации** — классы, с которыми есть прямая связь: наследование,
  композиция, агрегация или указатель.

| Класс | Поля | Методы | Ассоциации (связанные классы) |
| --- | ---: | ---: | --- |
| Address | 7 | 12 | Customer, DeliveryOrder, DeliveryZone, DeliveryRoute, Pizzeria, Supplier |
| CardPayment | 5 | 9 | Payment, Money |
| Cashier | 2 | 8 | Employee, Money, PaymentService |
| CashPayment | 1 | 5 | Payment, Money |
| Chef | 3 | 10 | Employee, KitchenTicket, KitchenService |
| Complaint | 7 | 15 | Entity, Customer, Order, Pizzeria |
| ConsoleUI | 2 | 11 | MainMenu |
| Courier | 4 | 10 | Employee, DeliveryOrder, CourierAssignment, DeliveryService |
| CourierAssignment | 6 | 15 | Courier, DeliveryOrder, DeliveryService |
| Customer | 3 | 9 | Person, Address, Money, Order, Pizzeria |
| DeliveryOrder | 6 | 19 | Order, Address, DeliveryZone, Courier, DeliveryService, CourierAssignment |
| DeliveryRoute | 2 | 11 | Address |
| DeliveryService | 3 | 15 | DeliveryZone, Courier, CourierAssignment, DeliveryOrder, Address, Pizzeria |
| DeliveryZone | 9 | 17 | Address, Money, DeliveryOrder, DeliveryService |
| DineInOrder | 4 | 11 | Order, Table, Waiter, OrderService |
| Dough | 3 | 7 | Pizza, Money |
| Drink | 4 | 9 | MenuItem, Money |
| Employee | 3 | 10 | Person, Money, Shift, Pizzeria |
| Entity | 2 | 5 | Person, MenuItem, Order, SupplyOrder, Complaint, Review, Reservation, Shift, Table |
| Hall | 4 | 18 | Table, Reservation, Pizzeria |
| Ingredient | 6 | 10 | Money, Recipe, Topping, StockItem |
| InventoryService | 3 | 19 | Warehouse, Supplier, SupplyOrder, StockItem, Money, Pizzeria |
| KitchenQueue | 1 | 11 | KitchenTicket, KitchenService |
| KitchenService | 1 | 12 | KitchenQueue, KitchenTicket, Order, Chef, Pizzeria |
| KitchenTicket | 8 | 16 | Order, Chef, KitchenQueue, KitchenService |
| LoyaltyAccount | 4 | 12 | Money, Customer |
| MainMenu | 2 | 2 | ConsoleUI, Menu, Pizza, MenuItem |
| Menu | 3 | 15 | MenuCategory, MenuItem, Money, Pizzeria |
| MenuCategory | 3 | 13 | MenuItem |
| MenuItem | 4 | 11 | Entity, Money, MenuCategory, OrderItem |
| Money | 2 | 15 | Order, Payment, Receipt, PromoCode, StockItem |
| OnlinePayment | 4 | 8 | Payment, Money |
| Order | 7 | 34 | Entity, OrderItem, MenuItem, Payment, PromoCode, OrderService, Customer, DeliveryOrder, DineInOrder, TakeawayOrder |
| OrderItem | 5 | 10 | MenuItem, Money, Order |
| OrderService | 1 | 14 | Order, DineInOrder, DeliveryOrder, TakeawayOrder, Table, Address, DeliveryZone, Money, Pizzeria |
| Payment | 2 | 8 | Money, Order, PaymentService, CardPayment, CashPayment, OnlinePayment |
| PaymentService | 4 | 8 | Order, Payment, Cashier, Money, Pizzeria |
| Person | 3 | 8 | Entity, Employee, Customer |
| Pizza | 5 | 14 | MenuItem, PizzaSize, Dough, Sauce, Recipe, Topping |
| PizzaSize | 4 | 9 | Pizza, Money |
| Pizzeria | 13 | 36 | Menu, Hall, InventoryService, OrderService, KitchenService, DeliveryService, PaymentService, Employee, Customer, Review, Complaint, Reservation, Address |
| PizzeriaException | 1 | 2 | 11 наследников |
| PromoCode | 8 | 15 | Money, Order |
| Receipt | 6 | 15 | Money, Order, Payment, Line |
| Recipe | 4 | 10 | Ingredient, Money, Pizza |
| Reservation | 7 | 17 | Entity, Table, Customer, Hall |
| Review | 4 | 10 | Entity, Customer, Order, Pizzeria |
| Sauce | 4 | 8 | Pizza, Money |
| Shift | 5 | 14 | Entity, Employee, Money |
| StockItem | 5 | 19 | Ingredient, Money, Warehouse, SupplyOrder, InventoryService |
| Supplier | 7 | 12 | Address, Money, SupplyOrder, InventoryService |
| SupplyItem | 3 | 7 | Ingredient, Money, SupplyOrder |
| SupplyOrder | 5 | 18 | Entity, Supplier, SupplyItem, InventoryService, Warehouse |
| Table | 5 | 13 | Entity, Hall, Reservation, DineInOrder |
| TakeawayOrder | 4 | 11 | Order, OrderService, Money |
| Topping | 3 | 8 | Ingredient, Money, Pizza |
| Waiter | 3 | 10 | Employee, DineInOrder, Table |
| Warehouse | 1 | 18 | StockItem, SupplyOrder, InventoryService |
| Исключения (11 наследников) | 0 | 11 | PizzeriaException |

Вспомогательные вложенные структуры: `Receipt::Line`, `DeliveryRoute::Stop`,
`Recipe::IngredientAmount`.

Перечисления (15): `OrderStatus`, `PaymentStatus`, `Dough::Type`,
`Ingredient::Unit`, `Chef::SkillLevel`, `Courier::Vehicle`, `Employee::Status`,
`LoyaltyAccount::Tier`, `SupplyOrder::Status`, `Complaint::Category`,
`Complaint::Status`, `KitchenTicket::Status`, `Reservation::Status`,
`Table::Status`, `CourierAssignment::Status`.

## Исключения

Все исключения наследуются от `PizzeriaException` (базовый класс, хранит код
ошибки) и, в конечном счёте, от `std::runtime_error`.

| Исключение | Ситуация |
| --- | --- |
| `PizzeriaException` | Базовое исключение предметной области |
| `DeliveryZoneNotCoveredException` | Адрес вне зоны доставки |
| `EmptyOrderException` | Попытка оформить пустой заказ |
| `InsufficientFundsException` | Недостаточно средств для оплаты |
| `InsufficientStockException` | Недостаточно ингредиентов на складе |
| `InvalidOrderException` | Некорректные данные заказа |
| `InvalidPromoCodeException` | Промокод недействителен |
| `MenuItemUnavailableException` | Блюдо недоступно |
| `OrderNotFoundException` | Заказ не найден |
| `PaymentFailedException` | Платёж не прошёл |
| `ReservationConflictException` | Конфликт бронирования |
| `TableNotAvailableException` | Стол недоступен |

## Итоговая статистика

| Показатель | Значение |
| --- | ---: |
| Классы | 69 |
| Поля | 240 |
| Методы | 729 |
| Ассоциации | 231 |
| Исключения | 12 |
| Перечисления | 15 |
| Модули | 12 |
| Файлы тестов | 12 |

## Сборка и запуск

Требования: CMake 3.14+, компилятор с поддержкой C++17 (GCC, Clang или MSVC).

```bash
# Из корня репозитория
cmake -S lab2 -B build
cmake --build build --parallel

# Linux / macOS
./build/bin/pizzeria_app

# Windows
build\bin\pizzeria_app.exe
```

Опции CMake:

| Опция | По умолчанию | Назначение |
| --- | --- | --- |
| `PIZZERIA_BUILD_TESTS` | `ON` | Собирать модульные тесты |
| `PIZZERIA_ENABLE_COVERAGE` | `OFF` | Инструментировать код для покрытия |
| `PIZZERIA_WARNINGS_AS_ERRORS` | `OFF` | Считать предупреждения компилятора ошибками |

## Тестирование и покрытие

```bash
# Обычный запуск тестов
ctest --test-dir build --output-on-failure

# Сборка с покрытием и проверка порога 90%
cmake -S lab2 -B build-cov -DPIZZERIA_ENABLE_COVERAGE=ON
cmake --build build-cov --parallel
ctest --test-dir build-cov --output-on-failure

gcovr -r lab2 \
  --filter "lab2/src/" \
  --exclude "lab2/src/main.cpp" \
  --fail-under-line 90 \
  --print-summary \
  build-cov
```

Текущее покрытие строк — около **98%**. Порог CI — не ниже **90%**.

## CI/CD

Пайплайн описан в [`.github/workflows/lab2.yml`](../.github/workflows/lab2.yml)
и запускается при push в `main`/`feature/*`, при pull request в `main` и при
создании тега `v*`.

Этапы:

1. **Статический анализ** — `cppcheck` с уровнями `warning,performance`;
   предупреждения приводят к падению сборки.
2. **Сборка и тесты** — CMake + CTest, все модульные тесты.
3. **Покрытие** — `gcovr`, порог 90% по строкам (исключая `main.cpp`).
4. **Артефакт** — собранный `pizzeria_app` загружается как GitHub Actions
   artifact.
5. **Релиз** — при push тега `v*` артефакт автоматически публикуется в
   GitHub Releases.

## Структура проекта

```text
lab2/
├── include/          # заголовочные файлы
│   ├── catalog/      # меню, блюда, рецепты
│   ├── cli/          # консольный интерфейс
│   ├── core/         # Entity, Money, Address
│   ├── delivery/     # зоны, маршруты, назначения курьеров
│   ├── exceptions/   # иерархия исключений
│   ├── finance/      # платежи, скидки, чеки
│   ├── inventory/    # склад, поставки, поставщики
│   ├── ordering/     # заказы и кухонная очередь
│   ├── people/       # сотрудники и клиенты
│   ├── quality/      # отзывы и жалобы
│   ├── services/     # сервисы и фасад Pizzeria
│   └── venue/        # зал, столы, брони, смены
├── src/              # реализация модулей и main.cpp
├── tests/            # модульные тесты (12 файлов)
├── CMakeLists.txt
└── README.md
```

## Технологии

- **C++17** — STL, умные указатели, `std::optional`, перечисления с областью
  видимости.
- **CMake 3.14+** — сборка библиотеки `pizzeria_core`, приложения и тестов.
- **CTest** — запуск модульных тестов.
- **gcovr / gcov** — измерение покрытия кода.
- **cppcheck** — статический анализ.
- **GitHub Actions** — CI/CD и публикация релизов.
