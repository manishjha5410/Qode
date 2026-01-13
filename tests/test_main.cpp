#include "test_framework.h"

void test_parser_trade();
void test_parser_quote();
void test_cache_updates();
void test_cache_concurrency();

int main() {
    test_parser_trade();
    test_parser_quote();
    test_cache_updates();
    test_cache_concurrency();
    
    print_test_summary();
    
    return (g_tests_failed == 0) ? 0 : 1;
}
