#include "check.hpp"
int main() {
    for (auto& t : registry()) {
        int before = failures();
        t.fn();
        std::printf("%s %s\n", failures() == before ? "ok  " : "FAIL", t.name);
    }
    std::printf("%zu tests, %d failures\n", registry().size(), failures());
    return failures() ? 1 : 0;
}
