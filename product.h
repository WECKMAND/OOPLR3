#pragma once

#include "attributes.h"

#include <memory>
#include <string>

enum class Category {
    Electronics,
    Clothing,
    Food,
    Gift
};

std::string to_string(Category category);

class Product {
public:
    Product(const Product&) = default;

    //для копирования используется clone()
    Product& operator=(const Product&) = delete;

    virtual ~Product() = default;

    virtual std::unique_ptr<Product> clone() const = 0;

    virtual std::string type_name() const = 0;

    int id() const noexcept;
    const std::string& name() const noexcept;
    Category category() const noexcept;
    std::string category_name() const;

    const Price& price() const noexcept;
    const Weight& weight() const noexcept;
    const Quantity& quantity() const noexcept;

    void set_price(const Price& price);
    void set_quantity(const Quantity& quantity);

    
    //при недопустимой дельте изменения выбрасывается исключение а состояние товара остаётся прежним
    void change_quantity(int delta);

    std::string to_string() const;

protected:
    Product(std::string name, Price price, Weight weight,
            Category category, Quantity quantity);

private:
    int id_;
    std::string name_;
    Price price_;
    Weight weight_;
    Category category_;
    Quantity quantity_;
};

class Electronics : public Product {
protected:
    Electronics(std::string name, Price price, Weight weight, Quantity quantity);
};

class Clothing : public Product {
protected:
    Clothing(std::string name, Price price, Weight weight, Quantity quantity);
};

class Food : public Product {
protected:
    Food(std::string name, Price price, Weight weight, Quantity quantity);
};


//ТОВАРЫ
class Smartphone final : public Electronics {
public:
    Smartphone(std::string name, Price price, Weight weight, Quantity quantity);
    Smartphone(const Smartphone&) = default;

    std::unique_ptr<Product> clone() const override;
    std::string type_name() const override;
};

class Laptop final : public Electronics {
public:
    Laptop(std::string name, Price price, Weight weight, Quantity quantity);
    Laptop(const Laptop&) = default;

    std::unique_ptr<Product> clone() const override;
    std::string type_name() const override;
};

class TShirt final : public Clothing {
public:
    TShirt(std::string name, Price price, Weight weight, Quantity quantity);
    TShirt(const TShirt&) = default;

    std::unique_ptr<Product> clone() const override;
    std::string type_name() const override;
};

class Jacket final : public Clothing {
public:
    Jacket(std::string name, Price price, Weight weight, Quantity quantity);
    Jacket(const Jacket&) = default;

    std::unique_ptr<Product> clone() const override;
    std::string type_name() const override;
};

class Milk final : public Food {
public:
    Milk(std::string name, Price price, Weight weight, Quantity quantity);
    Milk(const Milk&) = default;

    std::unique_ptr<Product> clone() const override;
    std::string type_name() const override;
};

class Bread final : public Food {
public:
    Bread(std::string name, Price price, Weight weight, Quantity quantity);
    Bread(const Bread&) = default;

    std::unique_ptr<Product> clone() const override;
    std::string type_name() const override;
};

//подарок
class GiftProduct final : public Product {
public:
    GiftProduct();
    GiftProduct(const GiftProduct&) = default;

    std::unique_ptr<Product> clone() const override;
    std::string type_name() const override;
};
