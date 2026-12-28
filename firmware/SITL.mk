CXX      := g++
INCLUDES := sitl_harness sitl_harness/arduino_mock $(wildcard lib/*) $(wildcard sitl_harness/hardware_sim/*)
DEFINES  := SERIAL_RX_BUFFER_SIZE=1024 SERIAL_TX_BUFFER_SIZE=1024 RADIO_BAUD=57600 ARDUINO=10808 SITL_EXCLUDE
CXXFLAGS := $(addprefix -I, $(INCLUDES)) $(addprefix -D, $(DEFINES)) -MMD -MP -g

# the majority of this is just windows libraries
# the -static is because we were pulling in the wrong C++ .dlls (from the RUST ESP32 project), resulting in crazy crashes
# LDFLAGS  := -luser32 -lgdi32 -ld3d11 -ldxgi -ld3dcompiler -ldwmapi -lole32 -luuid -lshlwapi -lsetupapi -lws2_32 -static
LDFLAGS :=

# Sources
SRC := sitl_harness/main.cpp sitl_harness/sitl_entry.cpp \
			 src/ec_main.cpp \
			 $(filter-out lib/fdcan/fdcan_toad.cpp, $(wildcard lib/*/*.cpp)) \
			 sitl_harness/arduino_mock/api/String.cpp \
			 sitl_harness/arduino_mock/api/Stream.cpp \
			 $(wildcard sitl_harness/arduino_mock/*.cpp) \
			 $(wildcard sitl_harness/hardware_sim/*/*.cpp)

# TODO - ideally we don't use String.cpp, newlib_mock.cpp, or Stream.cpp

# 	$(GEN_DIR)/pid_diagram.cpp \
# 	$(GEN_DIR)/flight_history.cpp \
# 	$(filter-out %demo.cpp,$(wildcard UI/imgui/*.cpp UI/implot/*.cpp UI/implot3d/*.cpp)) \
# 	UI/imgui/backends/imgui_impl_win32.cpp \
# 	UI/imgui/backends/imgui_impl_dx11.cpp

# Build paths
BUILD_DIR := sitl_harness/build
OBJ := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(SRC))

TARGET := sitl.exe

.PHONY: all clean

all: $(TARGET)

# Link
$(TARGET): $(OBJ)
	$(CXX) $^ -o $@ $(LDFLAGS)

# Compile
$(OBJ): $(BUILD_DIR)/%.o: %.cpp
	@if not exist "$(dir $@)" mkdir "$(dir $@)"
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	@if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"
	@if exist $(TARGET) del /q $(TARGET)

# Include dependency files
-include $(OBJ:.o=.d)