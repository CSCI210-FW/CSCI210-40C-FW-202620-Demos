#include "product.h"

void Product::setProdCode(std::string prodCode)
{
    this->prodCode = prodCode;
}

void Product::setQoh(int qoh)
{
    this->qoh = qoh;
}

void Product::setPrice(double price)
{
    this->price = price;
}

std::string Product::getProdCode() const
{
    return prodCode;
}

int Product::getQoh() const
{
    return qoh;
}

double Product::getPrice() const
{
    return price;
}
