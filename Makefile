CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
PYTHON   ?= python3

INPUT ?= data/fb_ntwk.txt
OUT   ?= out
ARGS  ?=

SRC := src/main.cpp src/mcl.cpp
HDR := src/mcl.h

.PHONY: all debug run viz demo clean

all: mcl

mcl: $(SRC) $(HDR)
	$(CXX) $(CXXFLAGS) $(SRC) -o $@

# address + undefined behavior sanitizers
debug: $(SRC) $(HDR)
	$(CXX) -std=c++17 -g -O1 -Wall -Wextra -fsanitize=address,undefined $(SRC) -o mcl

run: mcl
	./mcl $(INPUT) -o $(OUT) $(ARGS)

viz:
	$(PYTHON) scripts/visualize.py --input $(INPUT) --supernodes $(OUT)/supernodes.txt --out $(OUT)/graph.png

demo: run viz

clean:
	rm -f mcl
	rm -rf $(OUT)
