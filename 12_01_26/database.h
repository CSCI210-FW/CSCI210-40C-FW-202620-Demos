#ifndef DB_H
#define DB_H

#include <sqlite3.h>
#include <string>
#include <stdexcept>

class Database
{
public:
    Database(std::string filename);
    sqlite3 *getDB() const;
    ~Database();

private:
    sqlite3 *db;
};

#endif