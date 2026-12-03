#ifndef PROD_H
#define PROD_H
#include <string>
class Product
{
public:
    void setProdCode(std::string prodCode);
    void setQoh(int qoh);
    void setPrice(double price);
    std::string getProdCode() const;
    int getQoh() const;
    double getPrice() const;

private:
    std::string prodCode;
    int qoh;
    double price;
};

#endif