#include "database.h"
#include "product.h"
#include <iostream>
#include <limits>
#include <sqlite3.h>
#include <string>
#include <iomanip>

void makeSale(Database &db);
void resetStream();
int pickCustomer(Database &db);
int getInteger(int low, int high);
int addCustomer(Database &db);
int createInvoice(Database &db, int cusNum);
Product pickProduct(Database &db);
int createLine(Database &db, int, Product, int);
int updateProduct(Database &db, std::string prodCode, int q);
int updateCustomer(Database &db, int cus, double amt);

int main()
{
    try
    {
        Database db("SaleCo.db");
        db.startQuery("pragma foreign_key;");
        db.runQuery();
        makeSale(db);
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }

    return 0;
}
void resetStream()
{
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

/*
    steps for making a sale
   // todo create an invoice
       // todo pick a customer
     //   todo add a new customer
        //todo create an invoice record
        //todo create line records for each product purchased
    //todo reduce quantity on hand for each product
    //todo update customer balance
*/
void makeSale(Database &db)
{
    db.startTransaction();
    int customerNumber = pickCustomer(db);
    if (customerNumber == -1)
    {
        std::cout << "No customer information available" << std::endl;
        db.rollback();
        return;
    }
    int invNumber = createInvoice(db, customerNumber);
    char more = 'y';
    int lineNum = 1;
    double total = 0;
    do
    {
        Product p = pickProduct(db);
        if (p.getProdCode().empty())
        {
            std::cout << "Error picking product." << std::endl;
            db.rollback();
            return;
        }
        else if (p.getProdCode() == "cancel")
        {
            std::cout << "Canceling Sale..." << std::endl;
            db.rollback();
            return;
        }
        try
        {
            int qty = createLine(db, invNumber, p, lineNum);
            if (qty == -2)
            {
                lineNum--;
            }
            total += qty * p.getPrice();
            try
            {
                updateProduct(db, p.getProdCode(), qty);
            }
            catch (...)
            {
                db.rollback();
                std::cout << "Error updating product." << std::endl;
                return;
            }
        }
        catch (...)
        {
            db.rollback();
            std::cout << "Error creating line." << std::endl;
            return;
        }

        std::cout << "Would you like another product? ";
        std::cin >> more;
        std::cout << std::endl;
        lineNum++;

    } while (more == 'y');
    try
    {
        updateCustomer(db, customerNumber, total);
    }
    catch (...)
    {
        db.rollback();
        std::cout << "Error updating customer." << std::endl;
        return;
    }
    std::cout << "inserted invoice #" << invNumber << std::endl;
    db.commit();
}
int getInteger(int low, int high)
{
    int retInt;
    std::cin >> retInt;
    while (!std::cin || retInt < low || retInt > high)
    {
        if (!std::cin)
            resetStream();
        std::cout << "That is not a valid choice! Try again!" << std::endl;
        std::cin >> retInt;
    }
    return retInt;
}

int addCustomer(Database &db)
{
    std::string query = "insert into customer(cus_fname, cus_lname, cus_phone)\n"
                        "values(@fname, @lname, @phone)";
    std::string fname;
    std::string lname;
    std::string phone;
    std::cout << "Enter the customer first name: ";
    std::getline(std::cin >> std::ws, fname);
    std::cout << "Enter the customer last name: ";
    std::cin >> std::ws; // filter whitespace from front of input stream
    std::getline(std::cin, lname);
    std::cout << "Enter the customer phone number: ";
    std::getline(std::cin >> std::ws, phone);
    db.startQuery(query);
    db.bindQuery("@fname", fname);
    db.bindQuery("@lname", lname);
    db.bindQuery("@phone", phone);
    db.runQuery();
    int cusCode = sqlite3_last_insert_rowid(db.getDB());

    return cusCode;
}

int createInvoice(Database &db, int cusNum)
{
    try
    {
        std::string query = "insert into invoice (cus_code, inv_date) values(@customer, @date)";
        db.startQuery(query);
        db.bindQuery("@customer", cusNum);
        char formatDate[80];
        time_t currentDate = time(NULL);
        strftime(formatDate, 80, "%F", localtime(&currentDate));
        db.bindQuery("@date", formatDate);
        db.runQuery();
        int invNum = sqlite3_last_insert_rowid(db.getDB());
        return invNum;
    }
    catch (std::exception e)
    {
        std::cout << e.what() << std::endl;
        std::cout << db.getQueryStr() << std::endl;
        return -1;
    }

    return 0;
}

Product pickProduct(Database &db)
{
    Product p;
    try
    {
        std::string query = "select p_code, p_descript, p_qoh, p_price from product";
        db.startQuery(query);
        sqlite3_stmt *result = db.getQuery();
        int count = 1;
        int choice = 0;
        std::cout << "Please choose a product:" << std::endl;
        int rc;
        do
        {
            rc = sqlite3_step(result);
            if (rc == SQLITE_DONE)
                break;
            std::cout << count++ << ". " << sqlite3_column_text(result, 0);
            std::cout << " - " << sqlite3_column_text(result, 1);
            std::cout << " (Quantity on Hand: " << sqlite3_column_text(result, 2) << ")";
            std::cout << std::endl;
        } while (rc == SQLITE_ROW);
        std::cout << count << ". Cancel Invoice" << std::endl;
        choice = getInteger(1, count);
        if (choice == count)
        {
            db.finishQuery();
            p.setProdCode("cancel");
            return p;
        }
        sqlite3_reset(result);
        for (int i = 0; i < choice; i++)
        {
            sqlite3_step(result);
        }
        p.setProdCode(reinterpret_cast<const char *>(sqlite3_column_text(result, 0)));
        p.setQoh(sqlite3_column_int(result, 2));
        p.setPrice(sqlite3_column_double(result, 3));
    }
    catch (std::exception e)
    {
        std::cout << e.what() << std::endl;
    }
    return p;
}

int createLine(Database &db, int invNumber, Product p, int lineNum)
{
    int quantity;
    std::cout << "How many would you like? (Quantity on hand: " << p.getQoh() << ") Enter 0 to cancel: ";
    std::cin >> quantity;
    std::cout << std::endl;

    while (!std::cin || quantity < 1 || quantity > p.getQoh())
    {

        if (!std::cin)
            resetStream();
        else if (quantity == 0)
        {
            return -2;
        }
        std::cout << "The amount entered is invalid. Please try again." << std::endl;
        std::cout << "How many would you like? (Quantity on hand: " << p.getQoh() << ") Enter 0 to cancel: ";
        std::cin >> quantity;
        std::cout << std::endl;
    }
    std::string query = "insert into line (inv_number, line_number, p_code, line_units, line_price) values (@invNum,@lineNum,@prodCode,@lineUnits,@linePrice)";
    db.startQuery(query);
    db.bindQuery("@invNum", invNumber);
    db.bindQuery("@lineNum", lineNum);
    db.bindQuery("@prodCode", p.getProdCode());
    db.bindQuery("@lineUnits", quantity);
    db.bindQuery("@linePrice", p.getPrice());
    db.runQuery();
    return quantity;
}

int updateProduct(Database &db, std::string prodCode, int q)
{
    std::string query = "update product set p_qoh = p_qoh - @qoh where p_code = @prodCode";
    db.startQuery(query);
    db.bindQuery("@qoh", q);
    db.bindQuery("@prodCode", prodCode);
    db.runQuery();

    return 0;
}

int updateCustomer(Database &db, int cus, double amt)
{
    std::string query = "update customer set cus_balance = cus_balance + @amt where cus_code = @cus";
    db.startQuery(query);
    db.bindQuery("@amt", amt);
    db.bindQuery("@cus", cus);
    db.runQuery();

    return 0;
}

int pickCustomer(Database &db)
{
    const int CUS_CODE = 0;
    const int CUS_NAME = 1;
    std::string query = "select cus_code, cus_fname || ' ' || cus_lname as name\n"
                        "from customer\n";
    try
    {
        db.startQuery(query);
        sqlite3_stmt *result = db.getQuery();

        int count = 1;
        int choice = 0;
        std::cout << "Please choose a customer: " << std::endl;

        while (sqlite3_step(result) == SQLITE_ROW)
        {
            std::cout << count++ << ". " << sqlite3_column_text(result, CUS_CODE);
            std::cout << " - " << sqlite3_column_text(result, CUS_NAME);
            std::cout << std::endl;
        }
        std::cout << count << ". Add New Customer" << std::endl;
        choice = getInteger(1, count);
        if (choice == count)
        {
            return addCustomer(db);
        }
        sqlite3_reset(result);
        for (int i = 0; i < choice; i++)
        {
            sqlite3_step(result);
        }
        int cusCode = sqlite3_column_int(result, CUS_CODE);
        db.finishQuery();
        return cusCode;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return -1;
    }

    return 0;
}
