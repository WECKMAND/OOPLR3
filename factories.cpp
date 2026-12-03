#include "factories.h"

std::unique_ptr<Product> SmartphoneFactory::create_product(
    const std::string& name, const Price& price,
    const Weight& weight, const Quantity& quantity) const {
    return std::make_unique<Smartphone>(name, price, weight, quantity);
}

std::unique_ptr<Product> LaptopFactory::create_product(
    const std::string& name, const Price& price,
    const Weight& weight, const Quantity& quantity) const {
    return std::make_unique<Laptop>(name, price, weight, quantity);
}

std::unique_ptr<Product> TShirtFactory::create_product(
    const std::string& name, const Price& price,
    const Weight& weight, const Quantity& quantity) const {
    return std::make_unique<TShirt>(name, price, weight, quantity);
}

std::unique_ptr<Product> JacketFactory::create_product(
    const std::string& name, const Price& price,
    const Weight& weight, const Quantity& quantity) const {
    return std::make_unique<Jacket>(name, price, weight, quantity);
}

std::unique_ptr<Product> MilkFactory::create_product(
    const std::string& name, const Price& price,
    const Weight& weight, const Quantity& quantity) const {
    return std::make_unique<Milk>(name, price, weight, quantity);
}

std::unique_ptr<Product> BreadFactory::create_product(
    const std::string& name, const Price& price,
    const Weight& weight, const Quantity& quantity) const {
    return std::make_unique<Bread>(name, price, weight, quantity);
}
