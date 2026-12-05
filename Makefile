.PHONY: all clean

CXX = g++
CXXFLAGS = -std=c++20

# Where the Earley library is. Override on the command line if it is somewhere
# else:   make EARLEY_DIR=/path/to/Earley
EARLEY_DIR ?= Earley

all: clean
	flex scanner.lex
	$(CXX) $(CXXFLAGS) -I$(EARLEY_DIR)/include -o hw2 *.c *.cpp $(EARLEY_DIR)/src/*.cpp
clean:
	rm -f lex.yy.* hw2
