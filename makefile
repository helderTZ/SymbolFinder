CXX=g++
CXXFLAGS=-Wall -Wextra -g
LDFLAGS=-ldl

all: libSymbolFinder.so example

example: example.cpp makefile libSymbolFinder.so
	$(CXX) -o example example.cpp -L. -lSymbolFinder -Wl,-rpath=. $(CXXFLAGS) $(LDFLAGS)

libSymbolFinder.so: SymbolFinder.cpp SymbolFinder.hpp
	$(CXX) -fPIC -rdynamic -shared -o libSymbolFinder.so SymbolFinder.cpp $(CXXFLAGS) $(LDFLAGS)

.PHONY: clean

clean:
	if [ -f example ]; then rm example; fi
	if [ -f libSymbolFinder.so ]; then rm libSymbolFinder.so; fi
