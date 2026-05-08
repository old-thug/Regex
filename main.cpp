#include <cstdio>
#include "regex.hpp"

int main() {
    const char *regex_str = ".*\\.c";
    Regex regex = Regex::init(regex_str)
        .expect([]() {
            printf("error: failed to compile regex\n");
        });

    for (const auto test: { "main.c", "main.cpp", "bc" }) {
        if (regex.match(test)) {
            printf("test('%s', %s): passed\n", regex_str, test);
        } else {
            printf("test('%s', %s): failed\n", regex_str, test);
        }
    }
    
    return 0;
}
