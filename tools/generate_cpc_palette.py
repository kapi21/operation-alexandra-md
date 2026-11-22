
# Palette CPC Plus (Approximate) from extract_cpc_to_png.py
CPC_PALETTE = [
    (0, 0, 0),          # 0: Black
    (0, 0, 128),        # 1: Dark Blue
    (0, 0, 255),        # 2: Blue
    (128, 0, 0),        # 3: Dark Red
    (128, 0, 128),      # 4: Dark Magenta
    (128, 0, 255),      # 5: Magenta
    (255, 0, 0),        # 6: Red
    (255, 0, 128),      # 7: Pink
    (255, 0, 255),      # 8: Bright Pink
    (0, 128, 0),        # 9: Dark Green
    (0, 128, 128),      # 10: Dark Cyan
    (0, 128, 255),      # 11: Sky Blue
    (128, 128, 0),      # 12: Dark Yellow
    (128, 128, 128),    # 13: Gray
    (128, 128, 255),    # 14: Light Blue
    (255, 255, 255),    # 15: White
]

def rgb_to_sms(r, g, b):
    # Quantize 0-255 to 0-3
    # 0 -> 0
    # 128 -> 2
    # 255 -> 3
    def quant(val):
        if val < 64: return 0
        if val < 192: return 2 # 128 approx
        return 3               # 255 approx
    
    sms_r = quant(r)
    sms_g = quant(g)
    sms_b = quant(b)
    
    # 00BBGGRR
    byte = (sms_b << 4) | (sms_g << 2) | sms_r
    return byte

print("const unsigned char cpc_default_palette[] = {")
for i, (r, g, b) in enumerate(CPC_PALETTE):
    sms_color = rgb_to_sms(r, g, b)
    print(f"    0x{sms_color:02X}, // {i}: RGB({r},{g},{b})")
print("};")
