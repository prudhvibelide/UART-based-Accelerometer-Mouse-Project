# UART-Based Accelerometer Mouse

## Project Overview
This project implements a motion-controlled mouse using an STM32F091RC Nucleo-64 board and a BMA400 3-axis accelerometer. Unlike traditional mouse implementations that use USB HID, this project uses UART communication to send mouse commands to a computer, which are then translated into actual mouse movements by a Python receiver application.

## Hardware Requirements
- STM32F091RC Nucleo-64
- Bosch BMA400 3-Axis Accelerometer
- 2 Tactile Buttons (optional)
- Jumper Wires
- Breadboard
- USB cable (to connect Nucleo board to computer)

## Hardware Connections

### Accelerometer Connections (I2C)
The BMA400 accelerometer communicates with the STM32 using I2C protocol.

| STM32F091RC | BMA Sensor  | Description          |
|-------------|-------------|----------------------|
| PB8 (D15)   | SCL         | I2C Clock            |
| PB9 (D14)   | SDA         | I2C Data             |
| 3.3V        | VDD         | Power Supply         |
| GND         | GND         | Ground               |
| GND         | SDO         | Address Select (SDO pin to GND for address 0x14) |

### Button Connections
Two tactile buttons are used for left and right mouse clicks.

| Button     | STM32F091RC Pin | Description     |
|------------|-----------------|-----------------|
| Left Button| PC13            | Active low with internal pull-up |
| Right Button| PA1            | Active low with internal pull-up |
| Common     | GND             | Connect other pin of both buttons to ground |

### LED Connection
The on-board LED is used for status indication.

| LED        | STM32F091RC Pin | Description     |
|------------|-----------------|-----------------|
| Status LED | PA5             | Built-in LED on Nucleo board |

### UART Connection
The UART connection to the computer is handled through the ST-Link on the Nucleo board which provides a virtual COM port.

| UART       | STM32F091RC Pin | Description     |
|------------|-----------------|-----------------|
| TX         | PA2             | USART2 TX pin   |
| RX         | PA3             | USART2 RX pin   |

## Software Architecture

### Module Descriptions

#### 1. Main Module (`main.c/h`)
- **Responsibility**: Overall system control and state machine
- **Key Functions**:
  - `main()`: System initialization and main loop
  - `SystemClock_Config()`: Configure system clock
  - `SysTick_Handler()`: 1ms system tick for timing
  - `Delay_ms()`: Millisecond delay function
- **State Machine States**:
  - `STATE_INIT`: Initial state during system initialization
  - `STATE_CALIBRATING`: Accelerometer calibration in progress
  - `STATE_IDLE`: Waiting for accelerometer movement
  - `STATE_MOVING`: Active cursor movement detected
  - `STATE_ERROR`: Error condition (e.g., accelerometer initialization failed)

#### 2. BMA400 I2C Driver (`bma400_i2c.c/h`)
- **Responsibility**: I2C communication with the BMA400 accelerometer
- **Key Functions**:
  - `I2C_Init()`: Initialize I2C peripheral
  - `I2C_ReadReg()/I2C_WriteReg()`: Register access functions
  - `I2C_ReadMulti()`: Read multiple registers in one transaction
  - `BMA400_Init()`: Initialize and configure the accelerometer
  - `BMA400_ReadAccel()`: Read acceleration data from all three axes
  - `BMA400_ReadXAxis()/YAxis()/ZAxis()`: Read individual axis data
  - `Calibrate_Accelerometer()`: Perform zero-position calibration
  - `BMA400_SimpleDiagnostic()`: Basic hardware test routine

#### 3. UART Module (`uart.c/h`)
- **Responsibility**: Send mouse commands via UART and debug messages
- **Key Functions**:
  - `UART_Init()`: Initialize UART peripheral at 9600 baud
  - `UART_SendChar()/SendString()/SendNum()/SendHex()`: Communication utilities
  - `Send_MouseMove()`: Send cursor movement commands
  - `Send_MouseClick()`: Send mouse click commands
  - `Send_UART_Packet()`: Format and send data packets with protocol

#### 4. GPIO Module (`gpio.c/h`)
- **Responsibility**: Handle buttons and LED indicators
- **Key Functions**:
  - `GPIO_Init()`: Initialize GPIO pins for buttons and LEDs
  - `Read_LeftButton()/Read_RightButton()`: Get button states
  - `LED_On()/LED_Off()/LED_Toggle()`: Control status LED
  - `Process_Buttons()`: Process button inputs with debouncing
  - `Update_LED()`: Update LED status based on system state

#### 5. Test Module (`test.c/h`)
- **Responsibility**: Comprehensive test framework for hardware and system validation
- **Key Functions**:
  - `Run_All_Tests()`: Execute the complete test suite
  - Hardware tests: I2C, BMA400, buttons, LED
  - Integration tests: Movement conversion, button handling, state machine
  - Error tests: Error detection and handling, edge cases

#### 6. Python Receiver (`mouse_receiver.py`)
- **Responsibility**: Receive UART data and control mouse pointer
- **Key Functions**:
  - Establish serial connection to the STM32 board
  - Parse and validate incoming UART packets
  - Move the mouse cursor based on received acceleration data
  - Trigger mouse clicks based on button commands
  - Provide debug information and error handling

## UART Protocol

The firmware and Python application communicate using a simple UART protocol:

| Byte Position | Description | Value                                    |
|---------------|-------------|------------------------------------------|
| 0             | Start byte  | 0xAA                                     |
| 1             | Command     | 0x01: Move, 0x02: Left Click, 0x03: Right Click |
| 2             | Data 1      | X-axis movement (signed 8-bit) for Move command |
| 3             | Data 2      | Y-axis movement (signed 8-bit) for Move command |
| 4             | Checksum    | XOR of bytes 1-3                         |
| 5             | End byte    | 0xFF                                     |

## LED Status Indicators

The status LED provides visual feedback about the system state:

| State          | LED Pattern                     |
|----------------|--------------------------------|
| Idle           | Slow blink (100ms on every 1s) |
| Moving         | Solid on                       |
| Calibrating    | Fast blink (100ms on/off)      |
| Error          | Rapid blink (50ms on/off)      |

## Building and Running

### Building the Firmware
1. Import the project into STM32CubeIDE
2. Build the project for the STM32F091RC target
3. Flash the binary to the Nucleo board

### Python Receiver Implementation
Refer to the file "receiver.py" to see the code implementation of the python script.

### Running the Python Receiver
1. Install the required Python packages:
   ```
   pip install pyserial pyautogui
   ```

2. Run the receiver script:
   ```
   python mouse_receiver.py --port <your_serial_port>
   ```
   - On Windows, the port may be `COM3`, `COM4`, etc. Ex : python receiver.py --port COM4 --baud 9600
   - On Linux, it may be `/dev/ttyACM0` or similar
   - On macOS, it may be `/dev/cu.usbmodem...`

3. Hold the Nucleo board and tilt it to control the mouse cursor:
   - Tilt forward/backward: Move cursor up/down
   - Tilt left/right: Move cursor left/right
   - Press the left button (PC13): Left click
   - Press the right button (PA1): Right click

### Test Mode
The firmware includes a comprehensive test mode that can be enabled by defining `TEST_MODE` in the project settings. When enabled, the system will run a series of hardware and integration tests on startup.

## Troubleshooting

- **LED rapidly blinking**: Indicates an error state, usually with the accelerometer
- **"CHIP NOT DETECTED" message**: Verify BMA400 connections and address selection
- **No movement**: Check calibration and accelerometer initialization 
- **Erratic mouse movement**: Try adjusting the scaling factor in the Python receiver (change the 0.01 duration value or add a multiplier to x_move and y_move)
- **Serial port permission issues**: On Linux, you may need to run the script with sudo or add your user to the dialout group

## Known Limitations
- Acceleration values may need scaling adjustment for different use cases
- BMA400 error recovery is limited during operation
- Motion sensitivity depends on accelerometer calibration quality