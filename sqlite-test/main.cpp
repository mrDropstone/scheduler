#include <iostream>
#include <cassert>
#include <sqlite3.h>

struct DB {
    sqlite3 *db = nullptr;
    std::string path;
};

DB open_constraints(const std::string& path) {
    DB db;
    db.path = path;
    assert (sqlite3_open("test.db", &db.db) == SQLITE_OK);

    const char *create_sql = 
        "CREATE TABLE IF NOT EXISTS subjects ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT,"
        "difficulty INTEGER);"

        "CREATE TABLE IF NOT EXISTS teachers ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT);"

        "CREATE TABLE IF NOT EXISTS classes ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT);";

    char *error_msg = NULL;
    assert (sqlite3_exec(db.db, create_sql, NULL, NULL, &error_msg) == SQLITE_OK);

    const char *insert_sql = "INSERT INTO users (name, score) VALUES (?, ?);";
    sqlite3_stmt *stmt = NULL;
    return db;
}

int main(int argc, char *argv[]) {
    DB constraints = open_constraints("loh.db");
    return 0;
}
