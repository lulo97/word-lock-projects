#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

constexpr int kMaxLines = 99;

std::filesystem::path RepositoryRoot() {
    // CTest runs from the build directory; running the exe directly may use
    // build/tests/<Config>. Walk up until the CMake cache is found.
    std::filesystem::path dir = std::filesystem::current_path();
    for (int i = 0; i < 5; ++i) {
        if (std::filesystem::exists(dir / "CMakeCache.txt")) {
            return dir.parent_path();
        }
        if (!dir.has_parent_path()) {
            break;
        }
        dir = dir.parent_path();
    }
    return std::filesystem::current_path();
}

std::vector<std::filesystem::path> CppFilesIn(const std::filesystem::path& directory) {
    std::vector<std::filesystem::path> files;
    if (!std::filesystem::exists(directory)) {
        return files;
    }
    for (const auto& entry : std::filesystem::recursive_directory_iterator(directory)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        if (entry.path().extension() != ".cpp") {
            continue;  // Only .cpp files are checked; other formats are skipped.
        }
        files.push_back(entry.path());
    }
    return files;
}

int CountLines(const std::filesystem::path& file) {
    std::ifstream input(file, std::ios::binary);
    int lines = 0;
    std::string line;
    while (std::getline(input, line)) {
        ++lines;
    }
    return lines;
}

}  // namespace

TEST_CASE("All src .cpp files are under 100 lines", "[structure][maintainability]") {
    const std::filesystem::path src = RepositoryRoot() / "src";
    const auto files = CppFilesIn(src);
    REQUIRE(!files.empty());

    for (const auto& file : files) {
        const int lines = CountLines(file);
        INFO(file.filename().string() << " has " << lines << " lines");
        REQUIRE(lines < 100);
    }
}

constexpr size_t kMaxLineLength = 120;

// Strips string/char literals and comments so we only look at real code.
std::string StripLiteralsAndComments(const std::string& line, bool& inBlockComment) {
    std::string out;
    char quote = 0;
    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        const char next = i + 1 < line.size() ? line[i + 1] : '\0';
        if (inBlockComment) {
            if (c == '*' && next == '/') { inBlockComment = false; ++i; }
            continue;
        }
        if (quote) {
            if (c == '\\') { ++i; }
            else if (c == quote) { quote = 0; }
            continue;
        }
        if (c == '/' && next == '/') { break; }
        if (c == '/' && next == '*') { inBlockComment = true; ++i; continue; }
        if (c == '"' || c == '\'') { quote = c; continue; }
        out.push_back(c);
    }
    return out;
}

// True if the (already stripped) line has more than one top-level statement.
bool HasMultipleStatements(const std::string& code) {
    int semicolons = 0;
    int parenDepth = 0;
    for (const char c : code) {
        if (c == '(') { ++parenDepth; }
        else if (c == ')') { --parenDepth; }
        else if (c == ';' && parenDepth == 0) { ++semicolons; }
    }
    return semicolons > 1;
}

TEST_CASE("src .cpp files have one statement per line and bounded width",
          "[structure][maintainability]") {
    const auto files = CppFilesIn(RepositoryRoot() / "src");
    REQUIRE(!files.empty());

    for (const auto& file : files) {
        std::ifstream input(file, std::ios::binary);
        std::string line;
        bool inBlockComment = false;
        int n = 0;
        while (std::getline(input, line)) {
            ++n;
            INFO(file.generic_string() << ":" << n << " is " << line.size()
                                       << " chars (max " << kMaxLineLength << ")");
            REQUIRE(line.size() <= kMaxLineLength);

            const std::string code = StripLiteralsAndComments(line, inBlockComment);
            INFO(file.generic_string() << ":" << n << " has multiple statements: " << line);
            REQUIRE(!HasMultipleStatements(code));
        }
    }
}