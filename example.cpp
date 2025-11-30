#include "SymbolFinder.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <dll_path>" << std::endl;
        return 1;
    }

    SymbolFinder symbolFinder(argv[1]);
    std::vector<std::string>& symbols = symbolFinder.getSymbols();

    for(const auto& symbol : symbols) {
        std::cout << symbol << " ";
    }
    std::cout << "\n";
    std::cout << "Found " << symbols.size() << " symbols.\n";

    return 0;
}