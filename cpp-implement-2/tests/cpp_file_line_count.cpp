#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {
constexpr int kMaxLines = 99;
constexpr size_t kMaxLineLength = 120;

std::filesystem::path RepositoryRoot() {
    std::filesystem::path dir = std::filesystem::current_path();
    for (int i = 0; i < 5; ++i) {
        if (std::filesystem::exists(dir / "CMakeCache.txt")) return dir.parent_path();
        if (!dir.has_parent_path()) break;
        dir = dir.parent_path();
    }
    return std::filesystem::current_path();
}

std::vector<std::filesystem::path> CppFilesIn(const std::filesystem::path& directory) {
    std::vector<std::filesystem::path> files;
    if (!std::filesystem::exists(directory)) return files;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(directory)) {
        if (entry.is_regular_file() && entry.path().extension() == ".cpp")
            files.push_back(entry.path());
    }
    return files;
}

int CountLines(const std::filesystem::path& file) {
    std::ifstream input(file, std::ios::binary);
    int lines = 0;
    std::string line;
    while (std::getline(input, line)) ++lines;
    return lines;
}

bool IsExcludedTestFile(const std::filesystem::path& file) {
    const std::string name = file.filename().string();
    return name == "cpp_file_line_count.cpp" || name == "js_file_line_count.cpp";
}

std::string StripLiteralsAndComments(const std::string& line, bool& inBlock) {
    std::string out;
    char quote = 0;
    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        const char next = i + 1 < line.size() ? line[i + 1] : '\0';
        if (inBlock) { if (c == '*' && next == '/') { inBlock = false; ++i; } continue; }
        if (quote) { if (c == '\\') ++i; else if (c == quote) quote = 0; continue; }
        if (c == '/' && next == '/') break;
        if (c == '/' && next == '*') { inBlock = true; ++i; continue; }
        if (c == '"' || c == '\'') { quote = c; continue; }
        out.push_back(c);
    }
    return out;
}

bool HasMultipleStatements(const std::string& code) {
    int semicolons = 0, parenDepth = 0;
    for (const char c : code) {
        if (c == '(') ++parenDepth;
        else if (c == ')') --parenDepth;
        else if (c == ';' && parenDepth == 0) ++semicolons;
    }
    return semicolons > 1;
}

void RequireSmallFiles(const std::vector<std::filesystem::path>& files) {
    for (const auto& file : files) {
        INFO(file.generic_string() << " has " << CountLines(file) << " lines");
        REQUIRE(CountLines(file) < 100);
    }
}
}  // namespace

TEST_CASE("All src .cpp files are under 100 lines", "[structure][maintainability]") {
    const auto files = CppFilesIn(RepositoryRoot() / "src");
    REQUIRE(!files.empty());
    RequireSmallFiles(files);
}

TEST_CASE("All tests .cpp files are under 100 lines", "[structure][maintainability]") {
    std::vector<std::filesystem::path> files;
    for (const auto& file : CppFilesIn(RepositoryRoot() / "tests"))
        if (!IsExcludedTestFile(file)) files.push_back(file);
    REQUIRE(!files.empty());
    RequireSmallFiles(files);
}

TEST_CASE("src .cpp files have one statement per line and bounded width",
          "[structure][maintainability]") {
    const auto files = CppFilesIn(RepositoryRoot() / "src");
    REQUIRE(!files.empty());
    for (const auto& file : files) {
        std::ifstream input(file, std::ios::binary);
        std::string line;
        bool inBlock = false;
        int n = 0;
        while (std::getline(input, line)) {
            ++n;
            INFO(file.generic_string() << ":" << n << " width " << line.size());
            REQUIRE(line.size() <= kMaxLineLength);
            const std::string code = StripLiteralsAndComments(line, inBlock);
            INFO(file.generic_string() << ":" << n << " multiple statements: " << line);
            REQUIRE(!HasMultipleStatements(code));
        }
    }
}
