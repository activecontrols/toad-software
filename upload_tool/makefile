# Compiler and flags
CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O0 -g
CPPFLAGS := -MMD -MP -I./include -DDEBUG
LDFLAGS  := -lserialport

# Directories and files
BUILD_DIR := build
TARGET    := upload_tool

LIB_SRCS  := $(wildcard src/*.cpp)
LIB_OBJS  := $(LIB_SRCS:%.cpp=$(BUILD_DIR)/%.o)
MAIN_OBJ  := $(BUILD_DIR)/main.o

TEST_SRCS := $(wildcard tests/*.cpp)
TEST_BINS := $(TEST_SRCS:tests/%.cpp=$(BUILD_DIR)/tests/%)

DEPS := $(LIB_OBJS:.o=.d) $(MAIN_OBJ:.o=.d) $(TEST_SRCS:%.cpp=$(BUILD_DIR)/%.d)

# Default target
all: $(TARGET)

upload: $(TARGET)
	./$(TARGET)

# Link the executable
$(TARGET): $(LIB_OBJS) $(MAIN_OBJ)
	$(CXX) $^ -o $@ $(LDFLAGS)

# Compile source files into build/
$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

# Build and run testcases
tests: $(TEST_BINS)

test: $(TEST_BINS)
	@for t in $(TEST_BINS); do echo "Running $$t"; ./$$t || exit 1; done

$(BUILD_DIR)/tests/%: $(BUILD_DIR)/tests/%.o $(LIB_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $^ -o $@ $(LDFLAGS)

# Clean build artifacts
clean:
	rm -rf $(BUILD_DIR) $(TARGET)

.PHONY: all clean upload tests test
