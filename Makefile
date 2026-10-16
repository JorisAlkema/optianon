CXX ?= g++
CXXFLAGS ?= -std=c++17 -O3 -Wall -Wextra -Wpedantic -Iinclude -Iteexgraph/include -fopenmp

TEEX_SRCS = teexgraph/src/Graph.cpp \
            teexgraph/src/Timer.cpp \
            teexgraph/src/BDGraph.cpp \
            teexgraph/src/CenGraph.cpp

SRCS = src/graph_state.cpp \
       src/algorithms/greedy.cpp \
       src/algorithms/fast_tracking.cpp \
       src/algorithms/candidate_cache.cpp \
       src/algorithms/ct_batch.cpp \
       src/algorithms/lns.cpp \
       src/algorithms/multistart.cpp \
       src/algorithms/sana.cpp \
       src/main.cpp

OBJS = $(TEEX_SRCS:.cpp=.o) $(SRCS:.cpp=.o)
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
