# UDP Ports used in SITL

All ports are localhost::PORT.

| Port | TX     | RX     | Usage              | C++              |
| ---- | ------ | ------ | ------------------ | ---------------- |
| 8000 | UI     | FC     | Flight Radio Sim   | FlightRadio.cpp  |
| 8001 | FC     | UI     | Flight Radio Sim   | FlightRadio.cpp  |
| 8002 | Matlab | EC     | Sensor Data        | sitl_entry.cpp   |
| 8003 | EC     | Matlab | Actuator Data      | sitl_entry.cpp   |
| 8004 | Matlab | FC     | Sensor Data        | sitl_entry.cpp   |
| 8005 | FC     | Matlab | Actuator Data      | sitl_entry.cpp   |
| 8006 | FC     | EC     | CAN Bus Forwarding | CANBusLinker.cpp |
| 8007 | EC     | FC     | CAN Bus Forwarding | CANBusLinker.cpp |