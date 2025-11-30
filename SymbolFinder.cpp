#include "SymbolFinder.hpp"

#include <cstring>
#include <dlfcn.h>

void SymbolFinder::open_dll() {
    dll = dlopen(dll_name.c_str(), RTLD_NOW);
    if (!dll) { throw LoadDllException(); }
}

void SymbolFinder::get_link_map() {
    struct link_map* lm = nullptr;
    if (dlinfo(dll, RTLD_DI_LINKMAP, &lm) != 0) {
        throw LinkMapException();
    }
    base = lm->l_addr;
}

void SymbolFinder::find_symbols() {
    dl_iterate_phdr(SymbolFinder::find_symbols_impl, this);
}

SymbolFinder::SymbolFinder(const char* dll_name) : dll_name(dll_name) {
    open_dll();
    get_link_map();
    find_symbols();
}

SymbolFinder::~SymbolFinder() {
    dlclose(dll);
}

std::vector<std::string>& SymbolFinder::getSymbols() {
    return symbols;
}

size_t SymbolFinder::count_gnu_hash_symbols(ElfW(Dyn)* dyn) {
    ElfW(Word)* gnu_hash = nullptr;
    for (ElfW(Dyn)* d = dyn; d->d_tag != DT_NULL; d++) {
        if (d->d_tag == DT_GNU_HASH)
            gnu_hash = (ElfW(Word)*)(d->d_un.d_ptr);
    }
    if (!gnu_hash) return 0;

    uint32_t nbuckets    = gnu_hash[0];
    uint32_t symoffset   = gnu_hash[1];
    uint32_t bloom_words = gnu_hash[2];

    ElfW(Addr)* bloom = (ElfW(Addr)*)(gnu_hash + 4);
    uint32_t* buckets = (uint32_t*)(bloom + bloom_words);
    uint32_t* chains  = buckets + nbuckets;

    size_t max_chain = 0;

    for (uint32_t i = 0; i < nbuckets; i++) {
        uint32_t b = buckets[i];
        if (!b) continue;

        uint32_t idx = b - symoffset;

        while (true) {
            uint32_t h = chains[idx++];
            max_chain = std::max(max_chain, (size_t)idx);
            if (h & 1) break; // end of chain
        }
    }

    return max_chain + symoffset;
}

int SymbolFinder::find_symbols_impl(struct dl_phdr_info* info, size_t, void* data) {
    auto* symtable = reinterpret_cast<SymbolFinder*>(data);

    // Match by the memory load base of the module
    if (info->dlpi_addr != symtable->base) {
        return 0; // continue iterating, not this module
    }

    const ElfW(Phdr)* phdr = info->dlpi_phdr;
    ElfW(Dyn)* dynamic = nullptr;

    // locate PT_DYNAMIC segment
    for (int i = 0; i < info->dlpi_phnum; i++) {
        if (phdr[i].p_type == PT_DYNAMIC) {
            dynamic = (ElfW(Dyn)*)(info->dlpi_addr + phdr[i].p_vaddr);
            break;
        }
    }
    if (!dynamic) return 0;

    ElfW(Sym)* symtab = nullptr;
    const char* strtab = nullptr;
    size_t symbol_count = 0;

    // Parse dynamic entries
    for (ElfW(Dyn)* d = dynamic; d->d_tag != DT_NULL; d++) {
        switch (d->d_tag) {
            case DT_SYMTAB:
                // found symbol table
                symtab = reinterpret_cast<ElfW(Sym)*>(d->d_un.d_ptr);
                break;

            case DT_STRTAB:
                // found string table
                strtab = reinterpret_cast<const char*>(d->d_un.d_ptr);
                break;

            case DT_HASH: {
                // found SYSV hash, can get the number of symbols immeadiately
                auto* hashtab = reinterpret_cast<uint32_t*>(d->d_un.d_ptr);
                symbol_count = hashtab[1];
                break;
            }
        }
    }

    // If SYSV hash is missing, use GNU hash
    if (symbol_count == 0) {
        symbol_count = count_gnu_hash_symbols(dynamic);
    }

    if (!symtab || !strtab || symbol_count == 0) return 0;

    symtable->symbols.reserve(symbol_count);
    for (size_t i = 0; i < symbol_count; i++) {
        const char* name = strtab + symtab[i].st_name;
        symtable->symbols.emplace_back(name);
    }

    // found and collected all symbols, stop iterating
    return 1;
}