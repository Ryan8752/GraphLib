#pragma once

// 轻量测试框架：不依赖 GoogleTest/Catch2，保证 clone 后无需联网装依赖。
//
// 用法：
//   TEST_GROUP("core");                    // 每个测试文件开头声明一次
//   TEST(Graph_AddVertex_SequentialIds) {  // 测试函数名即测试名
//       CHECK(g.vertexCount() == 1);
//       CHECK_EQ(g.edgeCount(), 0);
//       CHECK_THROW(g.edge(0), std::out_of_range);
//   }
//
// 运行：
//   graphlib_tests               跑全部
//   graphlib_tests --list        列出测试组和测试
//   graphlib_tests --group core  只跑 core 组

#include <chrono>
#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace graphlib_test {

/// @brief 一条已注册的测试。
struct TestCase {
    std::string group;
    std::string name;
    std::string file;
    int line = 0;
    void (*fn)() = nullptr;
};

/// @brief 测试断言失败时抛出的异常，由运行器捕获并打印。
class Failure : public std::exception {
public:
    explicit Failure(std::string message) : message_(std::move(message)) {}

    const char* what() const noexcept override { return message_.c_str(); }

private:
    std::string message_;
};

/// @brief 全局测试注册表。函数内静态对象，避免跨翻译单元的静态初始化顺序问题。
inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

/// @brief 注册一个测试；由 TEST 宏在静态初始化阶段调用。
inline bool registerTest(const char* group, const char* name, const char* file, int line, void (*fn)()) {
    registry().push_back(TestCase{group, name, file, line, fn});
    return true;
}

/// @brief 是否为默认全量运行时应跳过的“按需”测试组。
///
/// 约定：组名以 `stress` 开头（如 `stress`、`stress_slow`）的组是性能/大规模压力测试，
/// 常规全量运行和 `ctest` 默认不执行；只有显式 `--group stress` 才会运行，
/// 避免拖慢日常回归。
inline bool isOptInGroup(const std::string& group) { return group.rfind("stress", 0) == 0; }

/// @brief 记录并抛出断言失败。
[[noreturn]] inline void fail(const char* file, int line, const std::string& message) {
    std::ostringstream os;
    os << file << ':' << line << ": " << message;
    throw Failure(os.str());
}

/// @brief CHECK_EQ 的实现：比较并在失败时打印两侧表达式与值。
template <typename A, typename B>
inline void checkEqual(const A& actual, const B& expected, const char* actualExpr, const char* expectedExpr,
                       const char* file, int line) {
    if (actual == expected) {
        return;
    }
    std::ostringstream os;
    os << "CHECK_EQ failed: " << actualExpr << " == " << expectedExpr << " (actual: " << actual
       << ", expected: " << expected << ')';
    fail(file, line, os.str());
}

/// @brief CHECK_THROW 的实现：要求表达式抛出指定异常。
template <typename Exception, typename Function>
inline void checkThrow(Function&& fn, const char* expr, const char* exceptionName, const char* file, int line) {
    try {
        fn();
    } catch (const Exception&) {
        return;
    } catch (const std::exception& e) {
        fail(file, line,
             std::string("CHECK_THROW(") + expr + ", " + exceptionName + ") caught a different exception: " + e.what());
    } catch (...) {
        fail(file, line,
             std::string("CHECK_THROW(") + expr + ", " + exceptionName + ") caught a non-standard exception");
    }
    fail(file, line, std::string("CHECK_THROW(") + expr + ", " + exceptionName + ") did not throw");
}

inline void printUsage(const char* program) {
    std::cout << "Usage: " << program << " [--list] [--group <name>]\n"
              << "  (no option)     run all tests except opt-in stress groups\n"
              << "  --list          list available test groups and tests\n"
              << "  --group <name>  run only tests in the given group (stress groups need this)\n"
              << "  --help          show this help\n";
}

/// @brief 测试程序入口：解析参数、运行、打印汇总。返回进程退出码。
inline int runMain(int argc, char** argv) {
    bool listOnly = false;
    std::string groupFilter;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--list") {
            listOnly = true;
        } else if (arg == "--group") {
            if (i + 1 >= argc) {
                std::cerr << "--group requires a group name\n";
                return 2;
            }
            groupFilter = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        } else {
            std::cerr << "unknown argument: " << arg << '\n';
            printUsage(argv[0]);
            return 2;
        }
    }

    std::vector<TestCase>& tests = registry();

    if (listOnly) {
        std::vector<std::string> groups;
        for (const TestCase& test : tests) {
            bool seen = false;
            for (const std::string& group : groups) {
                if (group == test.group) {
                    seen = true;
                    break;
                }
            }
            if (!seen) {
                groups.push_back(test.group);
            }
        }

        std::cout << "Available test groups (" << groups.size() << "):\n";
        for (const std::string& group : groups) {
            int count = 0;
            for (const TestCase& test : tests) {
                if (test.group == group) {
                    ++count;
                }
            }
            std::cout << "  " << group << " (" << count << " tests"
                      << (isOptInGroup(group) ? ", opt-in via --group)" : ")") << "\n";
        }

        std::cout << "\nAvailable tests (" << tests.size() << "):\n";
        for (const TestCase& test : tests) {
            std::cout << "  " << test.group << '.' << test.name << "  (" << test.file << ':' << test.line << ")\n";
        }
        return 0;
    }

    bool groupFound = groupFilter.empty();
    int runCount = 0;
    int passedCount = 0;
    int failedCount = 0;

    for (const TestCase& test : tests) {
        if (!groupFilter.empty()) {
            if (test.group != groupFilter) {
                continue;
            }
            groupFound = true;
        } else if (isOptInGroup(test.group)) {
            // 压力组默认跳过，只有 --group 显式点名时才运行。
            continue;
        }

        ++runCount;
        const auto start = std::chrono::steady_clock::now();
        bool passed = true;
        std::string failureMessage;

        try {
            test.fn();
        } catch (const Failure& failure) {
            passed = false;
            failureMessage = failure.what();
        } catch (const std::exception& e) {
            passed = false;
            failureMessage = std::string("unexpected exception: ") + e.what();
        } catch (...) {
            passed = false;
            failureMessage = "unknown exception";
        }

        const double elapsedMs =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();

        if (passed) {
            ++passedCount;
            std::cout << "[ PASS ] " << test.group << '.' << test.name << " (" << elapsedMs << " ms)\n";
        } else {
            ++failedCount;
            std::cout << "[ FAIL ] " << test.group << '.' << test.name << " (" << test.file << ':' << test.line
                      << ")\n";
            std::cout << "         " << failureMessage << '\n';
        }
    }

    if (!groupFilter.empty() && !groupFound) {
        std::cerr << "test group not found: " << groupFilter << '\n';
        return 2;
    }

    std::cout << "\n==== " << runCount << " tests, " << passedCount << " passed, " << failedCount << " failed ====\n";
    return failedCount == 0 ? 0 : 1;
}

}  // namespace graphlib_test

/// @brief 声明当前测试文件的测试组，必须出现在该文件所有 TEST 之前。
#define TEST_GROUP(group_name) \
    namespace {                \
    const char* const kCurrentTestGroup_ = group_name; \
    }

/// @brief 定义一个测试函数并注册到当前测试组。
#define TEST(test_name)                                                                          \
    static void test_name();                                                                     \
    namespace {                                                                                  \
    [[maybe_unused]] const bool test_name##_registered_ = ::graphlib_test::registerTest(          \
        kCurrentTestGroup_, #test_name, __FILE__, __LINE__, &test_name);                         \
    }                                                                                            \
    static void test_name()

/// @brief 条件为真；失败时中止当前测试并打印文件/行号。
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            ::graphlib_test::fail(__FILE__, __LINE__, std::string("CHECK failed: ") + #condition); \
        } \
    } while (0)

/// @brief 两值相等；失败时打印两侧表达式与实际值。
#define CHECK_EQ(actual, expected) \
    ::graphlib_test::checkEqual((actual), (expected), #actual, #expected, __FILE__, __LINE__)

/// @brief 表达式必须抛出指定异常类型。
#define CHECK_THROW(expression, exception_type)                                                   \
    ::graphlib_test::checkThrow<exception_type>([&]() { (void)(expression); }, #expression,        \
                                                #exception_type, __FILE__, __LINE__)
