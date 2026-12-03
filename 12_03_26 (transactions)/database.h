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
    sqlite3_stmt *getQuery() const;
    void startQuery(std::string queryStr);
    void bindQuery(std::string bindParam, std::string bindValue);
    void bindQuery(std::string bindParam, int bindValue);
    void bindQuery(std::string bindParam, double bindValue);
    void runQuery();
    void finishQuery();
    ~Database();
    void startTransaction();
    void commit();
    void rollback();
    std::string getQueryStr();

private:
    sqlite3 *db;
    sqlite3_stmt *query;
};

#endif