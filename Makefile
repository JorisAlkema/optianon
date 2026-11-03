CXX ?= g++
CXXFLAGS ?= -std=c++17 -O3 -Wall -Wextra -Wpedantic -Iinclude -fopenmp

SRCS = src/graph_state.cpp \
       src/algorithms/greedy.cpp \
       src/algorithms/fast_tracking.cpp \
       src/algorithms/lns.cpp \
       src/algorithms/multistart.cpp \
       src/algorithms/sana.cpp \
       src/algorithms/top_down_sweep.cpp \
       src/main.cpp

OBJS = $(SRCS:.cpp=.o)
DEPS = $(SRCS:.cpp=.d)
TARGET = optianon_run

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

# Rebuild objects when a header they include changes.
$(SRCS:.cpp=.o): DEPFLAGS = -MMD -MP

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

-include $(DEPS)

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)
