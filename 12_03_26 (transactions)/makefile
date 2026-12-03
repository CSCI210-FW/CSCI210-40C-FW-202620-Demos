TARGET_EXEC := main


# Find all the C and C++ files we want to compile
SRCS := $(wildcard *.cpp)
# Find .h dependencies so code will rebuild if headers change.
DEPS := $(wildcard *.h)
# Create the object targets
OBJS := $(SRCS:%=%.o)

CPPFLAGS :=  -pedantic-errors -g
LDFLAGS := -lsqlite3

# The final build step.
$(TARGET_EXEC): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS)


# Build step for C++ source
%.cpp.o: %.cpp $(DEPS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@


.PHONY: clean
clean:
	rm -r *.o main 