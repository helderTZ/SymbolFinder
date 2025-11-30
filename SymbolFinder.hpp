#ifndef SYMBOL_FINDER_H_
#define SYMBOL_FINDER_H_

#include <stdexcept>
#include <string>
#include <vector>
#include <link.h>
#include <elf.h>

struct LoadDllException: public std::runtime_error {
    LoadDllException()
        : std::runtime_error(dlerror())
    {}
};

struct LinkMapException: public std::runtime_error {
    LinkMapException()
        : std::runtime_error(dlerror())
    {}
};

class SymbolFinder {
private:
    std::string dll_name;
    void* dll;
    ElfW(Addr) base;
    std::vector<std::string> symbols;

    void open_dll();
    void get_link_map();
    void find_symbols();

    static int find_symbols_impl(struct dl_phdr_info* info, size_t, void* data);
    static size_t count_gnu_hash_symbols(ElfW(Dyn)* dyn);

public:
    SymbolFinder(const char* dll_name);

    ~SymbolFinder();

    std::vector<std::string>& getSymbols();
};

#endif // SYMBOL_FINDER_H_
