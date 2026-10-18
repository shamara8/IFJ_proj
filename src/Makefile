CC = gcc
CXX = g++

ifeq ($(USE_CLANG), 1)
	CC = clang
	CXX = clang++
endif

CFLAGS = -Wall -Wextra -pedantic -std=c11 -Werror
CXXFLAGS = -Wall -Wextra -pedantic -Werror -g -std=c++14
LDFLAGS = -lgtest -lgtest_main -pthread
EXEC = run_tests

C_OBJS = scanner.o
CXX_OBJS = test_scanner.o

all: $(EXEC)

$(EXEC): $(C_OBJS) $(CXX_OBJS)
	$(CXX) $(C_OBJS) $(CXX_OBJS) -o $(EXEC) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@
	
test: $(EXEC)
	./$(EXEC)

clean:
	rm rf *.o $(EXEC)

.PHONY: all test clean