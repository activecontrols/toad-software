CXX      := g++
INCLUDES := sitl_harness sitl_harness/arduino_mock $(wildcard lib/*) $(wildcard sitl_harness/hardware_sim/*)
DEFINES  := SERIAL_RX_BUFFER_SIZE=1024 SERIAL_TX_BUFFER_SIZE=1024 RADIO_BAUD=57600 ARDUINO=10808 SITL_EXCLUDE
CXXFLAGS := $(addprefix -I, $(INCLUDES)) $(addprefix -D, $(DEFINES)) -MMD -MP -g
FC_FLAGS := $(CXXFLAGS) -DTOAD_FLIGHT_CONTROLLER_ONLY
EC_FLAGS := $(CXXFLAGS) -DDTOAD_ENGINE_CONTROLLER_ONLY

# the majority of this is just windows libraries
# the -static is because we were pulling in the wrong C++ .dlls (from the RUST ESP32 project), resulting in crazy crashes
# LDFLAGS  := -luser32 -lgdi32 -ld3d11 -ldxgi -ld3dcompiler -ldwmapi -lole32 -luuid -lshlwapi -lsetupapi -lws2_32 -static
LDFLAGS := -lws2_32

# Sources - note that libraries are often EC/FC specific so are included manually
# Note that we don't include fdcan as it is entirely mocked out in SITL
SRC := $(wildcard sitl_harness/*.cpp) \
			 sitl_harness/arduino_mock/api/String.cpp \
			 sitl_harness/arduino_mock/api/Stream.cpp \
			 $(wildcard sitl_harness/arduino_mock/*.cpp) \
			 $(wildcard sitl_harness/hardware_sim/*/*.cpp) \
			 $(wildcard lib/error_counters/*.cpp) \
			 $(wildcard lib/serial_comms/*.cpp)

# TODO - ideally we don't use String.cpp, newlib_mock.cpp, or Stream.cpp

SRC_FC := $(SRC) src/fc_main.cpp
SRC_EC := $(SRC) src/ec_main.cpp \
					$(wildcard lib/pressure_sensors/*.cpp) \
          $(wildcard lib/RS485/*.cpp) \
					$(wildcard lib/solenoid_valves/*.cpp) \
					$(wildcard lib/spark/*.cpp) \
					$(wildcard lib/temperature_sensors/*.cpp) \
					$(wildcard lib/throttle_valves/*.cpp) \
					$(wildcard lib/tvc_actuators/*.cpp) \
					$(wildcard lib/valve_controller/*.cpp) \

# Build paths
BUILD_DIR := sitl_harness/build
OBJ_FC := $(patsubst %.cpp,$(BUILD_DIR)/fc/%.o,$(SRC_FC))
OBJ_EC := $(patsubst %.cpp,$(BUILD_DIR)/ec/%.o,$(SRC_EC))

TARGET := sitl_fc.exe sitl_ec.exe

.PHONY: all clean

all: $(TARGET)

# Link (FC)
sitl_fc.exe: $(OBJ_FC)
	$(CXX) $^ -o $@ $(LDFLAGS)

# Link (EC)
sitl_ec.exe: $(OBJ_EC)
	$(CXX) $^ -o $@ $(LDFLAGS)

# Compile (FC)
$(BUILD_DIR)/fc/%.o: %.cpp
	@if not exist "$(dir $@)" mkdir "$(dir $@)"
	$(CXX) $(FC_FLAGS) -c $< -o $@

# Compile (EC)
$(BUILD_DIR)/ec/%.o: %.cpp
	@if not exist "$(dir $@)" mkdir "$(dir $@)"
	$(CXX) $(EC_FLAGS) -c $< -o $@

clean:
	@if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"
	@if exist $(TARGET) del /q $(TARGET)

# Include dependency files
-include $(OBJ:.o=.d)