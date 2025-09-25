#!/usr/bin/env python3
"""
UART Mouse Receiver

This script receives data from a UART-based mouse controller and
translates it into mouse movements on the computer.

Author: Prudhvi Raj Belide
"""

import serial
import time
import argparse
import sys
import pyautogui

# Protocol constants
START_BYTE = 0xAA
END_BYTE = 0xFF
CMD_MOVE = 0x01
CMD_LEFT_CLICK = 0x02
CMD_RIGHT_CLICK = 0x03

# State machine states
STATE_WAITING_START = 0
STATE_CMD = 1
STATE_DATA1 = 2
STATE_DATA2 = 3
STATE_CHECKSUM = 4
STATE_END = 5

def calculate_checksum(cmd, data1, data2):
    """Calculate XOR checksum."""
    return cmd ^ data1 ^ data2

def process_packet(cmd, data1, data2):
    """Process a complete packet and control the mouse accordingly."""
    if cmd == CMD_MOVE:
        # Convert data bytes to signed values (2's complement)
        x = data1 if data1 < 128 else data1 - 256
        y = data2 if data2 < 128 else data2 - 256
        
        # Move the mouse
        try:
            # Get current position to allow relative movement
            curr_x, curr_y = pyautogui.position()
            pyautogui.moveTo(curr_x + x, curr_y + y)
            print(f"Mouse move: x={x}, y={y}")
        except Exception as e:
            print(f"Error moving mouse: {e}")
    
    elif cmd == CMD_LEFT_CLICK:
        try:
            pyautogui.click(button='left')
            print("Left click")
        except Exception as e:
            print(f"Error left clicking: {e}")
    
    elif cmd == CMD_RIGHT_CLICK:
        try:
            pyautogui.click(button='right')
            print("Right click")
        except Exception as e:
            print(f"Error right clicking: {e}")
    
    else:
        print(f"Unknown command: 0x{cmd:02x}")

def main():
    """Main function to run the UART mouse receiver."""
    parser = argparse.ArgumentParser(description='UART Mouse Receiver')
    parser.add_argument('--port', type=str, default='/dev/ttyACM0', help='Serial port to use')
    parser.add_argument('--baud', type=int, default=9600, help='Baud rate')
    parser.add_argument('--debug', action='store_true', help='Enable byte-level debug output')
    args = parser.parse_args()

    # Configure mouse control
    pyautogui.FAILSAFE = True  # Move mouse to corner to abort

    try:
        # Open serial port
        ser = serial.Serial(args.port, args.baud, timeout=1)
        print(f"Connected to {args.port} at {args.baud} baud")
        
        # State machine variables
        state = STATE_WAITING_START
        cmd = 0
        data1 = 0
        data2 = 0
        
        # Main loop
        while True:
            # Read one byte if available
            if ser.in_waiting > 0:
                byte = ord(ser.read(1))
                
                if args.debug:
                    print(f"Received byte: 0x{byte:02x}, State: {state}")
                
                # State machine
                if state == STATE_WAITING_START:
                    if byte == START_BYTE:
                        state = STATE_CMD
                        if args.debug:
                            print("Start byte detected")
                
                elif state == STATE_CMD:
                    cmd = byte
                    state = STATE_DATA1
                    if args.debug:
                        print(f"Command: 0x{cmd:02x}")
                
                elif state == STATE_DATA1:
                    data1 = byte
                    state = STATE_DATA2
                    if args.debug:
                        print(f"Data1: 0x{data1:02x}")
                
                elif state == STATE_DATA2:
                    data2 = byte
                    state = STATE_CHECKSUM
                    if args.debug:
                        print(f"Data2: 0x{data2:02x}")
                
                elif state == STATE_CHECKSUM:
                    expected_checksum = calculate_checksum(cmd, data1, data2)
                    if args.debug:
                        print(f"Checksum received: 0x{byte:02x}, expected: 0x{expected_checksum:02x}")
                    
                    if byte == expected_checksum:
                        state = STATE_END
                    else:
                        print(f"Checksum error: got 0x{byte:02x}, expected 0x{expected_checksum:02x}")
                        state = STATE_WAITING_START
                
                elif state == STATE_END:
                    if byte == END_BYTE:
                        # Process the complete valid packet
                        process_packet(cmd, data1, data2)
                        if args.debug:
                            print("End byte detected, packet processed")
                    else:
                        print(f"Expected end byte 0x{END_BYTE:02x}, got 0x{byte:02x}")
                    
                    # Reset to waiting for next packet
                    state = STATE_WAITING_START
            
            # Small delay to prevent CPU hogging
            time.sleep(0.001)
                
    except serial.SerialException as e:
        print(f"Serial error: {e}")
        return 1
    except KeyboardInterrupt:
        print("Program terminated by user")
        return 0
    finally:
        # Close serial port if it was opened
        if 'ser' in locals() and ser.is_open:
            ser.close()
            print("Serial port closed")
    
    return 0

if __name__ == "__main__":
    sys.exit(main())