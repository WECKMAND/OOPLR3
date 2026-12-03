#include "product.h"

#include <atomic>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {

std::atomic<int> next_product_id{1};

int generate_product_id() {
    return next_product_id.fetch_add(1, std::memory_order_relaxed);
}

} 

std::string to_string(Category category) {
    switch (category) {
    case Category::Electronics:
        return "Электроника";
    case Category::Clothing:
        return "Одежда";
    case Category::Food:
        return "Продукты";
    case Category::Gift:
        return "Подарок";
    }
    return "Неизвестная категория";
}

Product::Product(std::string name, Price price, Weight weight,
                 Category category, Quantity quantity)
    : id_(generate_product_id()),
      name_(std::move(name)),
      price_(std::move(price)),
      weight_(std::move(weight)),
      category_(category),
      quantity_(std::move(quantity)) {
    if (name_.empty()) {
        throw std::invalid_argument("Название товара не может быть пустым");
    }
}

int Product::id() const noexcept {
    return id_;
}

const std::string& Product::name() const noexcept {
    return name_;
}

Category Product::category() const noexcept {
    return category_;
}

std::string Product::category_name() const {
    return ::to_string(category_);
}

const Price& Product::price() const noexcept {
    return price_;
}

const Weight& Product::weight() const noexcept {
    return weight_;
}

const Quantity& Product::quantity() const noexcept {
    return quantity_;
}

void Product::set_price(const Price& price) {
    price_ = price;
}

void Product::set_quantity(const Quantity& quantity) {
    quantity_ = quantity;
}

void Product::change_quantity(int delta) {
    quantity_.change(delta);
}

std::string Product::to_string() const {
    std::ostringstream out;
    out << "ID: " << id_
        << " | тип: " << type_name()
        << " | название: " << name_
        << " | категория: " << category_name()
        << " | цена: " << price_.to_string()
        << " | вес: " << weight_.to_string()
        << " | остаток: " << quantity_.to_string();
    return out.str();
}

Electronics::Electronics(std::string name, Price price, Weight weight, Quantity quantity)
    : Product(std::move(name), std::move(price), std::move(weight),
              Category::Electronics, std::move(quantity)) {
}

Clothing::Clothing(std::string name, Price price, Weight weight, Quantity quantity)
    : Product(std::move(name), std::move(price), std::move(weight),
              Category::Clothing, std::move(quantity)) {
}

Food::Food(std::string name, Price price, Weight weight, Quantity quantity)
    : Product(std::move(name), std::move(price), std::move(weight),
              Category::Food, std::move(quantity)) {
}

Smartphone::Smartphone(std::string name, Price price, Weight weight, Quantity quantity)
    : Electronics(std::move(name), std::move(price), std::move(weight), std::move(quantity)) {
}

std::unique_ptr<Product> Smartphone::clone() const {
    return std::make_unique<Smartphone>(*this);
}

std::string Smartphone::type_name() const {
    return "Смартфон";
}

Laptop::Laptop(std::string name, Price price, Weight weight, Quantity quantity)
    : Electronics(std::move(name), std::move(price), std::move(weight), std::move(quantity)) {
}

std::unique_ptr<Product> Laptop::clone() const {
    return std::make_unique<Laptop>(*this);
}

std::string Laptop::type_name() const {
    return "Ноутбук";
}

TShirt::TShirt(std::string name, Price price, Weight weight, Quantity quantity)
    : Clothing(std::move(name), std::move(price), std::move(weight), std::move(quantity)) {
}

std::unique_ptr<Product> TShirt::clone() const {
    return std::make_unique<TShirt>(*this);
}

std::string TShirt::type_name() const {
    return "Футболка";
}

Jacket::Jacket(std::string name, Price price, Weight weight, Quantity quantity)
    : Clothing(std::move(name), std::move(price), std::move(weight), std::move(quantity)) {
}

std::unique_ptr<Product> Jacket::clone() const {
    return std::make_unique<Jacket>(*this);
}

std::string Jacket::type_name() const {
    return "Куртка";
}

Milk::Milk(std::string name, Price price, Weight weight, Quantity quantity)
    : Food(std::move(name), std::move(price), std::move(weight), std::move(quantity)) {
}

std::unique_ptr<Product> Milk::clone() const {
    return std::make_unique<Milk>(*this);
}

std::string Milk::type_name() const {
    return "Молоко";
}

Bread::Bread(std::string name, Price price, Weight weight, Quantity quantity)
    : Food(std::move(name), std::move(price), std::move(weight), std::move(quantity)) {
}

std::unique_ptr<Product> Bread::clone() const {
    return std::make_unique<Bread>(*this);
}

std::string Bread::type_name() const {
    return "Хлеб";
}

//подарок
GiftProduct::GiftProduct()
    : Product("Подарок", Price(0), Weight(0.0), Category::Gift, Quantity(1)) {
}

std::unique_ptr<Product> GiftProduct::clone() const {
    return std::make_unique<GiftProduct>(*this);
}

std::string GiftProduct::type_name() const {
    return "Подарок";
}
