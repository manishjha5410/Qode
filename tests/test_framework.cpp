#include "test_framework.h"

int g_tests_passed = 0;
int g_tests_failed = 0;

void print_test_summary() {
    std::cout << "\n======================================\n";
    std::cout << "Test Summary:\n";
    std::cout << GREEN << "Passed: " << g_tests_passed << RESET << "\n";
    if (g_tests_failed > 0) {
        std::cout << RED << "Failed: " << g_tests_failed << RESET << "\n";
    } else {
        std::cout << GREEN << "All tests passed!" << RESET << "\n";
    }
    std::cout << "======================================\n";
}
