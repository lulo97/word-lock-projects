#include "app.h"

#include <sstream>
#include <vector>

namespace pomodorolockcpp {

// CPU names whose integrated graphics are fast enough for local inference.
const std::vector<std::wstring>& IgpuCpuKeywords() {
    static const std::vector<std::wstring> keywords = [] {
        const wchar_t* rows = LR"KW(
ryzen ai max+ 395
ryzen ai max+ 392
ryzen ai max+ 388
ryzen ai max 390
ryzen ai max 385
core ultra x9
core ultra x7
ryzen ai 9 hx 370
ryzen ai 9 hx 375
core ultra 9 285h
core ultra 7 255h
ryzen ai 9 365
core ultra 7 258v
core ultra 7 268v
ryzen 7 8700g
ryzen 7 8845hs
ryzen 7 7840hs
ryzen 7 7735hs
)KW";
        std::wistringstream stream(rows);
        std::vector<std::wstring> values;
        std::wstring row;
        while (std::getline(stream, row)) {
            row = Trim(LowerWide(row));
            if (!row.empty()) values.push_back(row);
        }
        return values;
    }();
    return keywords;
}

}  // namespace pomodorolockcpp
