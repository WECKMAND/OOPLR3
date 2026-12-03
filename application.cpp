#include "application.h"

#include "commands.h"
#include "delivery.h"
#include "discounts.h"
#include "factories.h"
#include "mediator.h"

#include <algorithm>
#include <cctype>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {

std::string lower_copy(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return text;
}

std::unique_ptr<Product> make_product(ProductKind kind, const std::string& name,
                                      const Price& price, const Weight& weight,
                                      const Quantity& quantity) {
    switch (kind) {
    case ProductKind::Smartphone:
        return SmartphoneFactory().create_product(name, price, weight, quantity);
    case ProductKind::Laptop:
        return LaptopFactory().create_product(name, price, weight, quantity);
    case ProductKind::TShirt:
        return TShirtFactory().create_product(name, price, weight, quantity);
    case ProductKind::Jacket:
        return JacketFactory().create_product(name, price, weight, quantity);
    case ProductKind::Milk:
        return MilkFactory().create_product(name, price, weight, quantity);
    case ProductKind::Bread:
        return BreadFactory().create_product(name, price, weight, quantity);
    }
    throw std::invalid_argument("Неизвестный вид товара");
}

}  // namespace

std::string to_string(ProductKind kind) {
    switch (kind) {
    case ProductKind::Smartphone: return "Смартфон";
    case ProductKind::Laptop:     return "Ноутбук";
    case ProductKind::TShirt:     return "Футболка";
    case ProductKind::Jacket:     return "Куртка";
    case ProductKind::Milk:       return "Молоко";
    case ProductKind::Bread:      return "Хлеб";
    }
    return "Неизвестный товар";
}

ProductKind product_kind_from_string(const std::string& text) {
    const std::string key = lower_copy(text);

    if (key == "smartphone" || key == "phone" || key == "смартфон")
        return ProductKind::Smartphone;
    if (key == "laptop" || key == "ноутбук")
        return ProductKind::Laptop;
    if (key == "tshirt" || key == "t-shirt" || key == "футболка")
        return ProductKind::TShirt;
    if (key == "jacket" || key == "куртка")
        return ProductKind::Jacket;
    if (key == "milk" || key == "молоко")
        return ProductKind::Milk;
    if (key == "bread" || key == "хлеб")
        return ProductKind::Bread;

    throw std::invalid_argument("Неизвестный вид товара: " + text);
}

Category category_of(ProductKind kind) {
    switch (kind) {
    case ProductKind::Smartphone:
    case ProductKind::Laptop:
        return Category::Electronics;
    case ProductKind::TShirt:
    case ProductKind::Jacket:
        return Category::Clothing;
    case ProductKind::Milk:
    case ProductKind::Bread:
        return Category::Food;
    }
    throw std::invalid_argument("Неизвестный вид товара");
}

ProductKind default_product_kind(Category category) {
    switch (category) {
    case Category::Electronics:
        return ProductKind::Smartphone;
    case Category::Clothing:
        return ProductKind::TShirt;
    case Category::Food:
        return ProductKind::Milk;
    case Category::Gift:
        break;
    }
    throw std::invalid_argument("Товар-подарок не кладётся на склад");
}

Weight default_weight(ProductKind kind) {
    switch (kind) {
    case ProductKind::Smartphone: return Weight(0.2);
    case ProductKind::Laptop:     return Weight(2.0);
    case ProductKind::TShirt:     return Weight(0.2);
    case ProductKind::Jacket:     return Weight(1.0);
    case ProductKind::Milk:       return Weight(1.0);
    case ProductKind::Bread:      return Weight(0.5);
    }
    throw std::invalid_argument("Неизвестный вид товара");
}

Application::Application(std::size_t max_active_per_customer)
    : manager_(std::make_shared<OrderManager>(max_active_per_customer)),
      mediator_(std::make_unique<ShopMediator>(
          manager_,
          [this](int product_id) { return find_product_shared(product_id); })) {
}

Application::~Application() = default;


//склады

int Application::create_warehouse(std::size_t capacity) {
    auto warehouse = std::make_unique<Warehouse>(capacity); 
    const int id = next_warehouse_id_++;
    warehouses_.emplace(id, std::move(warehouse));
    return id;
}

std::unique_ptr<Warehouse> Application::remove_warehouse(int id) {
    const auto it = warehouses_.find(id);
    if (it == warehouses_.end())
        throw std::out_of_range("Нет склада " + std::to_string(id));
    if (!it->second->empty())
        throw std::logic_error("Нельзя удалить непустой склад " + std::to_string(id));

    std::unique_ptr<Warehouse> removed = std::move(it->second);
    warehouses_.erase(it);
    return removed;
}

void Application::restore_warehouse(int id, std::unique_ptr<Warehouse> warehouse) {
    if (!warehouse)
        throw std::invalid_argument("Нельзя восстановить пустой склад");
    if (warehouses_.count(id) != 0)
        throw std::logic_error("Склад с ID " + std::to_string(id) + " уже существует");

    warehouses_.emplace(id, std::move(warehouse));
    if (id >= next_warehouse_id_) {
        next_warehouse_id_ = id + 1;
    }
}

bool Application::has_warehouse(int id) const {
    return warehouses_.count(id) != 0;
}

Warehouse& Application::find_warehouse(int id) {
    const auto it = warehouses_.find(id);
    if (it == warehouses_.end())
        throw std::out_of_range("Нет склада " + std::to_string(id));
    return *it->second;
}

const Warehouse& Application::find_warehouse(int id) const {
    const auto it = warehouses_.find(id);
    if (it == warehouses_.end())
        throw std::out_of_range("Нет склада " + std::to_string(id));
    return *it->second;
}

std::vector<int> Application::warehouse_ids() const {
    std::vector<int> ids;
    ids.reserve(warehouses_.size());
    for (const auto& item : warehouses_) {
        ids.push_back(item.first);
    }
    return ids;
}

//товары


int Application::add_product(int warehouse_id, ProductKind kind,
                             const std::string& name, const Price& price,
                             const Weight& weight, const Quantity& quantity) {
    Warehouse& warehouse = find_warehouse(warehouse_id);

    std::unique_ptr<Product> product = make_product(kind, name, price, weight, quantity);
    const int product_id = product->id();
    warehouse.add_product(std::move(product));  // проверит лимит и дубликат ID
    return product_id;
}

int Application::add_product(int warehouse_id, Category kind,
                             const std::string& name, const Price& price,
                             const Weight& weight, const Quantity& quantity) {
    return add_product(warehouse_id, default_product_kind(kind),
                       name, price, weight, quantity);
}

std::shared_ptr<Product> Application::remove_product(int warehouse_id, int product_id) {
    ensure_product_not_reserved(product_id);

    Warehouse& warehouse = find_warehouse(warehouse_id);

    std::shared_ptr<Product> product = warehouse.find_shared_by_id(product_id);
    if (!product)
        throw std::out_of_range("На складе " + std::to_string(warehouse_id) +
                                " нет товара " + std::to_string(product_id));

    if (!warehouse.remove_by_id(product_id))
        throw std::out_of_range("Не удалось снять товар " + std::to_string(product_id));

    return product;
}

void Application::restore_product(int warehouse_id, std::shared_ptr<Product> product) {
    if (!product)
        throw std::invalid_argument("Нельзя восстановить пустой товар");
    find_warehouse(warehouse_id).add_product(std::move(product));
}

void Application::transfer_product(int source_warehouse_id, int target_warehouse_id,
                                   int product_id) {
    Warehouse& source = find_warehouse(source_warehouse_id);
    Warehouse& target = find_warehouse(target_warehouse_id);

    if (!source.transfer_to(target, product_id)) {
        throw std::out_of_range("На складе " + std::to_string(source_warehouse_id) +
                                " нет товара " + std::to_string(product_id));
    }
}

void Application::change_product_quantity(int warehouse_id, int product_id, int delta) {
    Warehouse& warehouse = find_warehouse(warehouse_id);
    if (!warehouse.change_quantity(product_id, delta)) {
        throw std::out_of_range("На складе " + std::to_string(warehouse_id) +
                                " нет товара " + std::to_string(product_id));
    }
}

void Application::set_product_price(int warehouse_id, int product_id, const Price& price) {
    Warehouse& warehouse = find_warehouse(warehouse_id);
    if (!warehouse.set_price(product_id, price)) {
        throw std::out_of_range("На складе " + std::to_string(warehouse_id) +
                                " нет товара " + std::to_string(product_id));
    }
}

std::shared_ptr<Product> Application::find_product_shared(int product_id) const {
    for (const auto& item : warehouses_) {
        auto product = item.second->find_shared_by_id(product_id);
        if (product)
            return product;
    }
    return nullptr;
}

int Application::find_product_warehouse_id(int product_id) const {
    for (const auto& item : warehouses_) {
        if (item.second->find_by_id(product_id))
            return item.first;
    }
    throw std::out_of_range("Нет товара " + std::to_string(product_id));
}

std::size_t Application::product_count() const {
    std::size_t count = 0;
    for (const auto& item : warehouses_) {
        count += item.second->size();
    }
    return count;
}

//заказы


int Application::create_order(const std::string& customer,
                              std::shared_ptr<Delivery> delivery) {
    return create_order(customer, std::move(delivery), {});
}

int Application::create_order(const std::string& customer,
                              std::shared_ptr<Delivery> delivery,
                              const std::vector<OrderLineRequest>& lines) {
    if (customer.empty())
        throw std::invalid_argument("Имя покупателя не может быть пустым");
    if (!delivery)
        delivery = std::make_shared<CourierDelivery>();

    //посредник сам сделает
    auto order = mediator_->create_order(customer, std::move(delivery), lines);
    orders_.emplace(order->get_id(), order);
    current_order_ = order;
    return order->get_id();
}

std::shared_ptr<Order> Application::find_order(int id) const {
    const auto it = orders_.find(id);
    if (it == orders_.end())
        throw std::out_of_range("Нет заказа " + std::to_string(id));
    return it->second;
}

bool Application::has_order(int id) const {
    return orders_.count(id) != 0;
}

std::vector<std::shared_ptr<Order>> Application::orders() const {
    std::vector<std::shared_ptr<Order>> result;
    result.reserve(orders_.size());
    for (const auto& item : orders_) {
        result.push_back(item.second);
    }
    return result;
}

int Application::current_order_id() const {
    return current_order_ ? current_order_->get_id() : -1;
}

void Application::select_order(int id) {
    current_order_ = find_order(id);
}

void Application::add_item(int order_id, int warehouse_id, int product_id,
                           const Quantity& quantity) {
    if (quantity.value() <= 0)
        throw std::invalid_argument("Количество в заказе должно быть положительным");

    const auto order = find_order(order_id);
    if (order->get_status() != OrderStatus::Pending) {
        throw std::logic_error(
            "Состав заказа можно менять только до оплаты, а заказ " +
            to_string(order->get_status()));
    }

    //если одинаковое добавили то их в одну строку, тогда undo добавления
    //уменьшит то количество которое добавила команда.
    const auto& items = order->get_items();
    std::shared_ptr<Product> existing_product;
    Price existing_price;
    long long existing_quantity = 0;
    for (const auto& item : items) {
        if (item.from_stock && item.product && item.product->id() == product_id) {
            if (!existing_product) {
                existing_product = item.product;
                existing_price = item.price;
            }
            existing_quantity += item.quantity.value();
        }
    }

    if (existing_product) {
        const long long total = existing_quantity + quantity.value();
        if (total > std::numeric_limits<int>::max())
            throw std::overflow_error("Слишком большое количество в заказе");

        const long long available_after_return =
            static_cast<long long>(existing_product->quantity().value()) +
            existing_quantity;
        if (total > available_after_return) {
            throw std::out_of_range(
                "Недостаточно товара " + existing_product->name() +
                ": доступно " + std::to_string(available_after_return) +
                ", запрошено " + std::to_string(total));
        }

        while (order->remove_item(product_id)) {
        }
        order->add_item(existing_product, Quantity(static_cast<int>(total)),
                        existing_price);
        return;
    }

    Warehouse& warehouse = find_warehouse(warehouse_id);
    auto product = warehouse.find_shared_by_id(product_id);
    if (!product) {
        throw std::out_of_range("На складе " + std::to_string(warehouse_id) +
                                " нет товара " + std::to_string(product_id));
    }
    order->add_item(product, quantity);
}

void Application::add_item(int order_id, int product_id, const Quantity& quantity) {
    const int warehouse_id = find_product_warehouse_id(product_id);
    add_item(order_id, warehouse_id, product_id, quantity);
}

void Application::remove_item(int order_id, int product_id) {
    const auto order = find_order(order_id);
    if (order->get_status() != OrderStatus::Pending) {
        throw std::logic_error(
            "Состав заказа можно менять только до оплаты, а заказ " +
            to_string(order->get_status()));
    }
    if (!order->remove_item(product_id)) {
        throw std::out_of_range("В заказе " + std::to_string(order_id) +
                                " нет позиции с товаром " + std::to_string(product_id));
    }
}

void Application::reduce_item(int order_id, int product_id,
                              const Quantity& quantity) {
    if (quantity.value() <= 0)
        throw std::invalid_argument("Количество должно быть положительным");

    const auto order = find_order(order_id);
    if (order->get_status() != OrderStatus::Pending) {
        throw std::logic_error(
            "Состав заказа можно менять только до оплаты, а заказ " +
            to_string(order->get_status()));
    }
    const auto& items = order->get_items();

    std::shared_ptr<Product> product;
    Price existing_price;
    long long current = 0;
    for (const auto& item : items) {
        if (item.from_stock && item.product && item.product->id() == product_id) {
            if (!product) {
                product = item.product;
                existing_price = item.price;
            }
            current += item.quantity.value();
        }
    }

    if (!product) {
        throw std::out_of_range("В заказе " + std::to_string(order_id) +
                                " нет позиции с товаром " + std::to_string(product_id));
    }
    if (current < quantity.value()) {
        throw std::logic_error("Нельзя убрать из заказа больше, чем в нём есть");
    }

    while (order->remove_item(product_id)) {
    }

    const long long remaining = current - quantity.value();
    if (remaining > std::numeric_limits<int>::max())
        throw std::overflow_error("Слишком большое количество в заказе");
    if (remaining > 0) {
        order->add_item(product, Quantity(static_cast<int>(remaining)),
                        existing_price);
    }
}

void Application::set_status(int order_id, OrderStatus status) {
    const auto order = find_order(order_id);

    switch (status) {
    case OrderStatus::Pending:
        manager_->update_status(*order, status);
        break;
    case OrderStatus::Paid:
        mediator_->pay(*order);
        break;
    case OrderStatus::Shipped:
        mediator_->ship(*order);
        break;
    case OrderStatus::Delivered:
        mediator_->deliver(*order);
        break;
    case OrderStatus::Cancelled:
        mediator_->cancel(*order);
        break;
    }
}

void Application::pay_order(int order_id) {
    mediator_->pay(*find_order(order_id));
}

void Application::ship_order(int order_id) {
    mediator_->ship(*find_order(order_id));
}

void Application::deliver_order(int order_id) {
    mediator_->deliver(*find_order(order_id));
}

void Application::apply_discount(int order_id, std::shared_ptr<Discount> discount) {
    if (!discount)
        throw std::invalid_argument("Скидка не может быть пустой");

    const auto order = find_order(order_id);
    if (order->get_status() != OrderStatus::Pending) {
        throw std::logic_error(
            "Скидку можно применить только до оплаты, а заказ " +
            to_string(order->get_status()));
    }
    order->apply_discount(std::move(discount));
}

void Application::set_delivery(int order_id, std::shared_ptr<Delivery> delivery) {
    if (!delivery)
        throw std::invalid_argument("Доставка не может быть пустой");

    const auto order = find_order(order_id);
    if (order->get_status() != OrderStatus::Pending) {
        throw std::logic_error(
            "Доставку можно выбрать только до оплаты, а заказ " +
            to_string(order->get_status()));
    }
    order->set_delivery(std::move(delivery));
}

void Application::cancel_order(int order_id) {
    mediator_->cancel(*find_order(order_id));
}

void Application::remove_order(int order_id) {
    const auto it = orders_.find(order_id);
    if (it == orders_.end())
        throw std::out_of_range("Нет заказа " + std::to_string(order_id));

    if (is_active_status(it->second->get_status()))
        throw std::logic_error("Активный заказ нельзя удалить: сначала отмените его");

    if (current_order_ == it->second) {
        current_order_.reset();
    }
    orders_.erase(it);
}

void Application::restore_order(std::shared_ptr<Order> order) {
    if (!order)
        throw std::invalid_argument("Нельзя восстановить пустой заказ");
    if (orders_.count(order->get_id()) != 0)
        throw std::logic_error("Заказ с ID " + std::to_string(order->get_id()) +
                               " уже есть в приложении");
    orders_.emplace(order->get_id(), std::move(order));
}

void Application::discard_order(int order_id) {
    const auto order = find_order(order_id);

    if (is_active_status(order->get_status())) {
        mediator_->cancel(*order);
    }

    if (current_order_ == order) {
        current_order_.reset();
    }
    orders_.erase(order_id);
}

void Application::ensure_product_not_reserved(int product_id) const {
    for (const auto& item : orders_) {
        const auto& order = item.second;
        if (!order || !is_active_status(order->get_status()))
            continue;

        for (const auto& line : order->get_items()) {
            if (line.from_stock && line.product && line.product->id() == product_id) {
                throw std::logic_error(
                    "Нельзя удалить товар " + std::to_string(product_id) +
                    ": он зарезервирован в активном заказе " +
                    std::to_string(order->get_id()));
            }
        }
    }
}

const Price& Application::get_turnover() const {
    return manager_->get_turnover();
}

int Application::get_active_orders() const {
    return manager_->get_active_orders();
}

std::size_t Application::get_customer_count() const {
    return manager_->get_customer_count();
}

std::shared_ptr<Customer> Application::find_customer(const std::string& name) const {
    return manager_->get_customer(name);
}


//команды и история


void Application::execute(std::unique_ptr<Command> command) {
    if (!command)
        throw std::invalid_argument("Пустая команда");

    command->execute(*this);  // если бросит - в историю не попадёт
    history_.push_back(std::move(command));
}

void Application::undo_last() {
    if (history_.empty())
        throw std::logic_error("История команд пуста");
    if (!history_.back()->is_undoable())
        throw std::logic_error("Последнюю команду нельзя отменить");

    history_.back()->undo(*this);
    history_.pop_back();
}

bool Application::can_undo() const {
    return !history_.empty() && history_.back()->is_undoable();
}

std::size_t Application::history_size() const {
    return history_.size();
}

void Application::clear_history() {
    history_.clear();
}
