#!/usr/bin/env python3
"""
IHX to SMS Converter
Converts Intel HEX format (.ihx) to Sega Master System ROM format (.sms)
"""

import sys
import struct

def ihx_to_bin(ihx_file):
    """Convert IHX file to binary data"""
    rom = bytearray(0x8000)  # 32KB ROM
    
    with open(ihx_file, 'r') as f:
        for line in f:
            line = line.strip()
            if not line.startswith(':'):
                continue
            
            # Parse Intel HEX record
            byte_count = int(line[1:3], 16)
            address = int(line[3:7], 16)
            record_type = int(line[7:9], 16)
            
            if record_type == 0x00:  # Data record
                data = bytes.fromhex(line[9:9+byte_count*2])
                for i, byte in enumerate(data):
                    if address + i < len(rom):
                        rom[address + i] = byte
            elif record_type == 0x01:  # End of file
                break
    
    return bytes(rom)

def add_sms_header(rom_data):
    """Add SMS header to ROM"""
    # SMS header is at 0x7FF0-0x7FFF
    header = bytearray(rom_data)
    
    # TMR SEGA signature at 0x7FF0
    header[0x7FF0:0x7FF8] = b'TMR SEGA'
    
    # Checksum at 0x7FFA-0x7FFB (calculate later)
    checksum = 0
    for i in range(0, 0x7FF0):
        checksum = (checksum + header[i]) & 0xFFFF
    
    header[0x7FFA] = checksum & 0xFF
    header[0x7FFB] = (checksum >> 8) & 0xFF
    
    # Product code and version at 0x7FFC-0x7FFD
    header[0x7FFC] = 0x00  # Product code low
    header[0x7FFD] = 0x40  # Product code high + version
    
    # Region and ROM size at 0x7FFE
    header[0x7FFE] = 0x4C  # Export + 32KB
    
    return bytes(header)

def main():
    if len(sys.argv) < 3:
        print("Usage: python ihx2sms.py <input.ihx> <output.sms>")
        sys.exit(1)
    
    ihx_file = sys.argv[1]
    sms_file = sys.argv[2]
    
    print(f"Converting {ihx_file} to {sms_file}...")
    
    # Convert IHX to binary
    rom_data = ihx_to_bin(ihx_file)
    
    # Add SMS header
    sms_rom = add_sms_header(rom_data)
    
    # Write SMS file
    with open(sms_file, 'wb') as f:
        f.write(sms_rom)
    
    print(f"✓ Conversion complete: {len(sms_rom)} bytes")

if __name__ == "__main__":
    main()
