#include "Arduino.h"
#include "Async_Bus.h"
#include "SPI_Device.h"
#include "ec_pins.h"
#include "pt_calibration.h"
#include <array>

// device sims
#include "ADS131M02_Sim.h"
#include "MAX31856_Sim.h"

// note - everything inline so it is shared across compilation units

namespace SITL_Hardware {

inline PinStatus gpio_pin_status[144] = {};

inline UART_Bus UART_USB(0, 0);
inline UART_Bus UART2(PIN_RS485_2_RX, PIN_RS485_2_TX);                       // UART for RS485
inline UART_Bus UART3(PIN_HW_FALLBACK_SERIAL_RX, PIN_HW_FALLBACK_SERIAL_TX); // UART to G4
inline UART_Bus UART5(PIN_HW_COMM_SERIAL_RX, PIN_HW_COMM_SERIAL_TX);         // radio UART
inline UART_Bus UART6(PIN_RS485_6_RX, PIN_RS485_6_TX);                       // UART for RS485

inline std::array UARTs = {&UART_USB, &UART2, &UART3, &UART5, &UART6};

inline CAN_Bus FDCAN1(PIN_CAN_FC_RX, PIN_CAN_FC_TX);
inline CAN_Bus FDCAN2(PIN_CAN_TVC_RX, PIN_CAN_TVC_TX);

inline std::array CANs = {&FDCAN1, &FDCAN2};

inline ADS131M02_Sim PT_Board_1_2(PIN_PT_BOARD_1_2_CS, PT_CALIBRATION(1), PT_CALIBRATION(2));
inline ADS131M02_Sim PT_Board_3_4(PIN_PT_BOARD_3_4_CS, PT_CALIBRATION(3), PT_CALIBRATION(4));
inline ADS131M02_Sim PT_Board_5_6(PIN_PT_BOARD_5_6_CS, PT_CALIBRATION(5), PT_CALIBRATION(6));
inline ADS131M02_Sim PT_Board_7_8(PIN_PT_BOARD_7_8_CS, PT_CALIBRATION(7), PT_CALIBRATION(8));
inline ADS131M02_Sim PT_Board_9_10(PIN_PT_BOARD_9_10_CS, PT_CALIBRATION(9), PT_CALIBRATION(10));
inline ADS131M02_Sim PT_Board_11_12(PIN_PT_BOARD_11_12_CS, PT_CALIBRATION(11), PT_CALIBRATION(12));

inline MAX31856_Sim TC_Chip_1(PIN_TC_CHIP_1_CS);
inline MAX31856_Sim TC_Chip_2(PIN_TC_CHIP_2_CS);
inline MAX31856_Sim TC_Chip_3(PIN_TC_CHIP_3_CS);
inline MAX31856_Sim TC_Chip_4(PIN_TC_CHIP_4_CS);
inline MAX31856_Sim TC_Chip_5(PIN_TC_CHIP_5_CS);
inline MAX31856_Sim TC_Chip_6(PIN_TC_CHIP_6_CS);

inline SPI_Bus SPI1(PIN_PT_TC_SPI_1_MOSI, PIN_PT_TC_SPI_1_MISO, PIN_PT_TC_SPI_1_SCK,
                    {PT_Board_9_10, PT_Board_11_12, TC_Chip_3, TC_Chip_4, TC_Chip_5, TC_Chip_6});
inline SPI_Bus SPI3(PIN_PT_TC_SPI_3_MOSI, PIN_PT_TC_SPI_3_MISO, PIN_PT_TC_SPI_3_SCK,
                    {PT_Board_1_2, PT_Board_3_4, PT_Board_5_6, PT_Board_7_8, TC_Chip_1, TC_Chip_2});

inline std::array SPIs = {&SPI1, &SPI3};
} // namespace SITL_Hardware