#include "database.h"
#include <iostream>

Database::Database(std::string filename)
{
    int rc = sqlite3_open_v2(filename.c_str(), &db, SQLITE_OPEN_READWRITE, NULL);
    if (rc != SQLITE_OK)
    {
        sqlite3_close(db);
        throw std::runtime_error(sqlite3_errmsg(db));
    }
}

sqlite3 *Database::getDB() const
{
    return db;
}

sqlite3_stmt *Database::getQuery() const
{
    return nullptr;
}

void Database::startQuery(std::string queryStr)
{
    int rc = sqlite3_prepare_v2(db, queryStr.c_str(), -1, &query, NULL);
    if (rc != SQLITE_OK)
    {
        std::string error(sqlite3_errmsg(db));
        throw std::runtime_error(error + " " + queryStr);
    }
}

void Database::bindQuery(std::string bindParam, std::string bindValue)
{
    int rc = sqlite3_bind_text(query, sqlite3_bind_parameter_index(query, bindParam.c_str()), bindValue.c_str(), -1, SQLITE_TRANSIENT);
    if (rc != SQLITE_OK)
    {
        std::string error(sqlite3_errmsg(db));
        error = error + "\n" + sqlite3_expanded_sql(query);
        throw std::runtime_error(error);
    }
}

void Database::bindQuery(std::string bindParam, int bindValue)
{
    int rc = sqlite3_bind_int(query, sqlite3_bind_parameter_index(query, bindParam.c_str()), bindValue);
    if (rc != SQLITE_OK)
    {
        std::string error(sqlite3_errmsg(db));
        error = error + "\n" + sqlite3_expanded_sql(query);
        throw std::runtime_error(error);
    }
}

void Database::bindQuery(std::string bindParam, double bindValue)
{
    int rc = sqlite3_bind_double(query, sqlite3_bind_parameter_index(query, bindParam.c_str()), bindValue);
    if (rc != SQLITE_OK)
    {
        std::string error(sqlite3_errmsg(db));
        error = error + "\n" + sqlite3_expanded_sql(query);
        throw std::runtime_error(error);
    }
}

void Database::runQuery()
{
    int rc = sqlite3_step(query);
    if (rc != SQLITE_DONE)
    {
        sqlite3_finalize(query);
        throw std::runtime_error("Error stepping query");
    }
    std::cout << sqlite3_expanded_sql(query) << std::endl;
    sqlite3_finalize(query);
}

Database::~Database()
{
    sqlite3_close(db);
}
