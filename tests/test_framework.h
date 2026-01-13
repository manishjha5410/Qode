#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <iostream>
#include <string>
#include <vector>
#include <functional>

#define GREEN "\033[32m"
#define RED "\033[31m"
#define RESET "\033[0m"

extern int g_tests_passed;
extern int g_tests_failed;

void print_test_summary();

#define ASSERT_EQ(expected, actual) \
    if ((expected) != (actual)) { \
        std::cerr << RED << "[FAILED] " << __FILE__ << ":" << __LINE__ \
                  << " Expected " << (expected) << " but got " << (actual) << RESET << std::endl; \
        g_tests_failed++; \
    } else { \
        g_tests_passed++; \
    }

#define ASSERT_TRUE(condition) \
    if (!(condition)) { \
        std::cerr << RED << "[FAILED] " << __FILE__ << ":" << __LINE__ \
                  << " Condition " << #condition << " is false" << RESET << std::endl; \
        g_tests_failed++; \
    } else { \
        g_tests_passed++; \
    }

#endif
