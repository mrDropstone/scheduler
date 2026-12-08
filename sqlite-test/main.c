#include <stdio.h>
#include <assert.h>
#include "sqlite3.h"

int main(int argc, char *argv[]) {
    sqlite3 *db = NULL;
    assert (sqlite3_open("test.db", &db) == SQLITE_OK);

    const char *create_sql = 
        "CREATE TABLE IF NOT EXISTS subjects ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT,"
        "difficulty INTEGER)"

        "CREATE TABLE IF NOT EXISTS teachers ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT)"
        "CREATE TABLE IF NOT EXISTS classes ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT,"
        "subject_count INTEGER,"
        "subject_name TEXT)";

    char *error_msg = NULL;
    assert (sqlite3_exec(db, create_sql, NULL, NULL, &error_msg) == SQLITE_OK);

    const char *insert_sql = "INSERT INTO users (name, score) VALUES (?, ?);";
    sqlite3_stmt *stmt = NULL;


    return 0;
}
