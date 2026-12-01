#include "database.h"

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

Database::~Database()
{
    sqlite3_close(db);
}
