#include "tests/TestFramework.h"

#include <exception>
#include <iostream>

int main() {
    int passed = 0;
    int failed = 0;

    for (const auto &testCase : testfw::registry()) {
        try {
            testCase.body();
            std::cout << "[PASS] " << testCase.name << '\n';
            ++passed;
        } catch (const std::exception &error) {
            std::cerr << "[FAIL] " << testCase.name << ": " << error.what() << '\n';
            ++failed;
        }
    }

    std::cout << "Passed: " << passed << ", Failed: " << failed << '\n';
    return failed == 0 ? 0 : 1;
}

