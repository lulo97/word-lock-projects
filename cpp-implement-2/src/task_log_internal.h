#pragma once

#include "app.h"

namespace pomodorolockcpp {
namespace task_log {

extern const char* kNow;
extern const char* kToday;

const char* UnitOf(int v);
std::string ColumnText(sqlite3_stmt* statement, int column);
void BindIntOrNull(sqlite3_stmt* statement, int index, bool hasValue, int value);
int LookupMcqCorrect(int id, int choice);

}  // namespace task_log
}  // namespace pomodorolockcpp
