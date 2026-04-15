#pragma once

#include <functional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace testfw {

struct TestCase {
    std::string name;
    std::function<void()> body;
};

inline std::vector<TestCase> &registry() {
    static std::vector<TestCase> cases;
    return cases;
}

struct Registrar {
    Registrar(const std::string &name, std::function<void()> body) {
        registry().push_back(TestCase{name, std::move(body)});
    }
};

inline void assertTrue(bool condition, const std::string &message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename T, typename U>
inline void assertEqual(const T &actual, const U &expected, const std::string &message) {
    if (!(actual == expected)) {
        throw std::runtime_error(message);
    }
}

}  // namespace testfw

#define TEST_CASE(name)                                                                 \
    void name();                                                                        \
    static testfw::Registrar name##_registrar(#name, name);                            \
    void name()

#define ASSERT_TRUE(condition, message) testfw::assertTrue((condition), (message))
#define ASSERT_EQ(actual, expected, message) testfw::assertEqual((actual), (expected), (message))
