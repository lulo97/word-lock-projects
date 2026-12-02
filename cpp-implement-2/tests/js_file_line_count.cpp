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

bool IsVendorJs(const std::filesystem::path& path) {
    const std::string name = path.filename().string();
    if (name.size() >= 7 && name.substr(name.size() - 7) == ".min.js") {
        return true;
    }
    if (path.extension() == ".wasm") {
        return true;
    }
    return false;
}

std::vector<std::filesystem::path> JsFilesIn(const std::filesystem::path& directory) {
    std::vector<std::filesystem::path> files;
    if (!std::filesystem::exists(directory)) {
        return files;
    }
    for (const auto& entry : std::filesystem::recursive_directory_iterator(directory)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        const auto& path = entry.path();
        if (path.extension() != ".js") {
            continue;
        }
        if (IsVendorJs(path)) {
            continue;
        }
        files.push_back(path);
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

TEST_CASE("All src .js files are under 100 lines", "[structure][maintainability]") {
    const std::filesystem::path src = RepositoryRoot() / "src";
    const auto files = JsFilesIn(src);
    REQUIRE(!files.empty());

    for (const auto& file : files) {
        const int lines = CountLines(file);
        INFO(file.generic_string() << " has " << lines << " lines; line count >= 100, should split into more smaller js file");
        REQUIRE(lines < 100);
    }
}

// Returns true if the line looks like it has >1 statement.
bool HasMultipleStatements(const std::string& line) {
    int semicolons = 0;
    int parenDepth = 0;
    char quote = 0;
    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (quote) {
            if (c == '\\') { ++i; }
            else if (c == quote) { quote = 0; }
            continue;
        }
        if (c == '"' || c == '\'' || c == '`') { quote = c; continue; }
        if (c == '/' && i + 1 < line.size() && line[i + 1] == '/') { break; }
        if (c == '(') { ++parenDepth; }
        else if (c == ')') { --parenDepth; }
        else if (c == ';' && parenDepth == 0) { ++semicolons; }
    }
    return semicolons > 1;
}

TEST_CASE("src .js files have one statement per line", "[structure][maintainability]") {
    const auto files = JsFilesIn(RepositoryRoot() / "src");
    REQUIRE(!files.empty());

    for (const auto& file : files) {
        std::ifstream input(file, std::ios::binary);
        std::string line;
        int n = 0;
        while (std::getline(input, line)) {
            ++n;
            INFO(file.generic_string() << ":" << n << " has multiple statements: " << line);
            REQUIRE(!HasMultipleStatements(line));
        }
    }
}

#ifdef _WIN32
constexpr const char* kNullDevice = "NUL";
#else
constexpr const char* kNullDevice = "/dev/null";
#endif

bool NodeAvailable() {
    const std::string cmd = std::string("node --version > ") + kNullDevice + " 2>&1";
    return std::system(cmd.c_str()) == 0;
}

std::string ReadAll(const std::filesystem::path& file) {
    std::ifstream input(file, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

// Runs `node --check` on a file. Returns true on success; fills `output` with node's stderr on failure.
bool NodeSyntaxOk(const std::filesystem::path& file, std::string& output) {
    const std::filesystem::path errFile =
        std::filesystem::temp_directory_path() / "node_check_stderr.txt";
    std::string cmd = "node --check \"" + file.string() + "\" > " + kNullDevice +
                      " 2> \"" + errFile.string() + "\"";
#ifdef _WIN32
    cmd = "\"" + cmd + "\"";  // cmd.exe /c strips the outermost quotes
#endif
    const int rc = std::system(cmd.c_str());
    output = ReadAll(errFile);
    std::filesystem::remove(errFile);
    return rc == 0;
}

TEST_CASE("All src .js files pass node --check", "[structure][syntax]") {
    if (!NodeAvailable()) {
        SKIP("node is not available on PATH");
    }

    const auto files = JsFilesIn(RepositoryRoot() / "src");
    REQUIRE(!files.empty());

    for (const auto& file : files) {
        std::string output;
        const bool ok = NodeSyntaxOk(file, output);
        INFO(file.generic_string() << " failed syntax check:\n" << output);
        REQUIRE(ok);
    }
}