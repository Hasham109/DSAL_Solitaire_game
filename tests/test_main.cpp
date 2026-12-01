// test_main.cpp - runs every TEST_CASE registered in the linked test file.
#include <exception>
#include <iostream>

#include "TestFramework.h"

int main() {
    int casesFailed = 0;
    for (const testfw::TestCase& tc : testfw::registry()) {
        const int before = testfw::failureCount();
        try {
            tc.fn();
        } catch (const std::exception& e) {
            testfw::reportFailure(__FILE__, __LINE__, std::string("unexpected exception: ") + e.what());
        } catch (...) {
            testfw::reportFailure(__FILE__, __LINE__, "unexpected non-standard exception");
        }
        const bool ok = testfw::failureCount() == before;
        if (!ok) ++casesFailed;
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << tc.name << "\n";
    }
    std::cout << "\n" << testfw::registry().size() << " test cases, " << testfw::checkCount()
              << " checks, " << casesFailed << " failed case(s), " << testfw::failureCount()
              << " failed check(s)\n";
    return testfw::failureCount() == 0 ? 0 : 1;
}
