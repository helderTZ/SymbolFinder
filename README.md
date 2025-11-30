# SymbolFinder

SymbolFinder is a small library that gives all symbol names from a given shared object as a vector of strings.

Example:
```c++
#include "SymbolFinder.hpp"

int main(int argc, char* argv[]) {
    // can throw if failed to find shared object
    SymbolFinder symbolFinder(argv[1]);

    for(const auto& symbol : symbolFinder.getSymbols()) {
        std::cout << symbol << "\n";
    }

    return 0;
}
```