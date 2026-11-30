#include "app.h"

namespace pomodorolockcpp {

std::wstring GetDatabaseInfoJson() {
    bool inMemory = false;
    if (g_db != nullptr) {
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(g_db, "PRAGMA database_list", -1, &statement, nullptr) ==
            SQLITE_OK) {
            while (sqlite3_step(statement) == SQLITE_ROW) {
                const unsigned char* file = sqlite3_column_text(statement, 2);
                if (file == nullptr || file[0] == '\0') {
                    inMemory = true;
                }
            }
            sqlite3_finalize(statement);
        }
    }
    return std::wstring(L"{\"available\":") + BoolLiteral(g_db != nullptr) +
           L",\"inMemory\":" + BoolLiteral(inMemory) + L"}";
}

}  // namespace pomodorolockcpp
