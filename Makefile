CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

all: huffman

huffman: main.o huffman.o
	$(CXX) $(CXXFLAGS) -o $@ $^

main.o: main.cpp huffman.h
	$(CXX) $(CXXFLAGS) -c main.cpp

huffman.o: huffman.cpp huffman.h
	$(CXX) $(CXXFLAGS) -c huffman.cpp

test: huffman
	./huffman encode test.txt test.huf
	./huffman decode test.huf test.out
	cmp test.txt test.out && echo "OK: файлы совпадают"

clean:
	rm -f *.o huffman test.huf test.out

.PHONY: all test clean
