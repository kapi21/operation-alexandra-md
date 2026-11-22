
# Amstrad CPC Hardware Color Map
# Value: (Name, R, G, B)
CPC_HW_COLORS = {
    0x54: ("Black", 0, 0, 0),         # 0
    0x44: ("Blue", 0, 0, 128),        # 1
    0x55: ("Bright Blue", 0, 0, 255), # 2
    0x5C: ("Red", 128, 0, 0),         # 3
    0x58: ("Magenta", 128, 0, 128),   # 4
    0x5D: ("Mauve", 128, 0, 255),     # 5
    0x4C: ("Bright Red", 255, 0, 0),  # 6
    0x45: ("Purple", 255, 0, 128),    # 7
    0x4D: ("Bright Magenta", 255, 0, 255), # 8
    0x56: ("Green", 0, 128, 0),       # 9
    0x46: ("Cyan", 0, 128, 128),      # 10
    0x57: ("Sky Blue", 0, 128, 255),  # 11
    0x5E: ("Yellow", 128, 128, 0),    # 12
    0x40: ("White", 128, 128, 128),   # 13 (Actually Grey/White depending on model)
    0x5F: ("Pastel Blue", 128, 128, 255), # 14 ? Need to verify
    0x4E: ("Orange", 255, 128, 0),    # 15
    0x4B: ("Pink", 255, 128, 128),     # 16 ?
    0x43: ("Pastel Magenta", 255, 128, 255), # 17 ?
    0x5E: ("Bright Green", 0, 255, 0), # 18
    0x42: ("Sea Green", 0, 255, 128),  # 19
    0x53: ("Bright Cyan", 0, 255, 255),# 20
    0x5A: ("Lime", 128, 255, 0),       # 21
    0x59: ("Pastel Green", 128, 255, 128), # 22
    0x5B: ("Pastel Cyan", 128, 255, 255),  # 23
    0x4A: ("Bright Yellow", 255, 255, 0),  # 24
    0x49: ("Pastel Yellow", 255, 255, 128),# 25
    0x4B: ("Bright White", 255, 255, 255), # 26
}

# The palette from H Data.asm (PALETA0)
# PALETA0 DB #54,#5f,#54,#4b,#54,#54,#54,#5f,#54,#54,#54,#5d,#54,#54,#54,#54,#4b
# Note: 17 entries. Last one might be border.
TARGET_PALETTE = [0x54, 0x5f, 0x54, 0x4b, 0x54, 0x54, 0x54, 0x5f, 0x54, 0x54, 0x54, 0x5d, 0x54, 0x54, 0x54, 0x54]

def rgb_to_sms(r, g, b):
    def quant(val):
        if val < 64: return 0
        if val < 192: return 2
        return 3
    sms_r = quant(r)
    sms_g = quant(g)
    sms_b = quant(b)
    return (sms_b << 4) | (sms_g << 2) | sms_r

print("const unsigned char alexandra_palette[] = {")
for i, val in enumerate(TARGET_PALETTE):
    if val in CPC_HW_COLORS:
        name, r, g, b = CPC_HW_COLORS[val]
        sms = rgb_to_sms(r, g, b)
        print(f"    0x{sms:02X}, // {i}: {name} (0x{val:02X}) -> RGB({r},{g},{b})")
    else:
        print(f"    0x00, // {i}: UNKNOWN (0x{val:02X})")
print("};")
