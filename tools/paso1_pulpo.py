import numpy as np
import matplotlib.pyplot as plt
from matplotlib.colors import ListedColormap, BoundaryNorm
import os

# --- CONFIGURATION ---
INPUT_DIR = "d:/@MIS PROYECTOS/OPA_SMS/operation-alexandra/project/Alexandre/"
FILE_TOP = "pulpo-arr.bin"
FILE_BOT = "pulpo-aba.bin"
OUTPUT_IMG = "d:/@MIS PROYECTOS/OPA_SMS/pulpo_step1.png"

# Pulpo is 4 bytes wide (8 pixels)
ANCHO_BYTES = 4 
ALTURA_HALF = 12

# CPC HARDWARE PALETTE MAPPING (HW Code -> RGB Hex)
# Source: Standard CPC Palette + Observations
CPC_PALETTE = {
    0x54: "#000000", # Black
    0x44: "#000080", # Blue
    0x55: "#0000FF", # Bright Blue
    0x5C: "#800000", # Red
    0x58: "#800080", # Magenta
    0x5D: "#808080", # Mauve (Grey-ish)
    0x4C: "#FF0000", # Bright Red
    0x45: "#FF0080", # Purple
    0x4D: "#FF00FF", # Bright Magenta
    0x56: "#008000", # Green
    0x46: "#008080", # Cyan
    0x57: "#0080FF", # Sky Blue
    0x5E: "#808000", # Yellow
    0x40: "#FFFFFF", # White (Standard)
    0x5F: "#80FFFF", # Pastel Cyan? (Commonly used for bright) -> Checking knowns: 5F often Pastel Blue/Cyan
    0x4E: "#FF8000", # Orange
    0x47: "#FF8080", # Pink
    0x4F: "#FF80FF", # Pastel Magenta
    0x52: "#80FF00", # Lime
    0x42: "#80FF80", # Pastel Green
    0x53: "#80FFFF", # Pastel Cyan
    0x4A: "#FFFF00", # Bright Yellow
    0x59: "#FFFF80", # Pastel Yellow
    0x4B: "#FFFFFF", # Bright White
    0x43: "#800000", # Rep?
    # Add fail-safes for weird codes
}

# RAINBOW DEBUG PALETTE
# To see the shape clearly
custom_palette_hex = [
    "#000000", # 0: Background/Transparent
    "#FF0000", # 1: Red
    "#00FF00", # 2: Green
    "#0000FF", # 3: Blue
    "#FFFF00", # 4: Yellow
    "#FF00FF", # 5: Magenta
    "#00FFFF", # 6: Cyan
    "#FFFFFF", # 7: White
    "#800000", # 8: Dark Red
    "#008000", # 9: Dark Green
    "#000080", # 10: Dark Blue
    "#808000", # 11: Olive
    "#800080", # 12: Purple
    "#008080", # 13: Teal
    "#C0C0C0", # 14: Silver
    "#808080", # 15: Grey
    "#FFA500"  # 16: Orange
]

def decode_cpc_sprite(data, width_bytes):
    # Padding
    rem = len(data) % width_bytes
    if rem: data += b'\x00' * (width_bytes - rem)
    
    arr = np.frombuffer(data, dtype=np.uint8)
    h = len(arr) // width_bytes
    img = np.zeros((h, width_bytes*2), dtype=int)
    
    for i, b in enumerate(arr):
        y, x = i // width_bytes, (i % width_bytes)*2
        # CPC Mode 0 Unshuffling
        img[y, x]   = ((b>>1)&1) + ((b>>5)&1)*2 + ((b>>3)&1)*4 + ((b>>7)&1)*8
        img[y, x+1] = ((b>>0)&1) + ((b>>4)&1)*2 + ((b>>2)&1)*4 + ((b>>6)&1)*8
    return img

def get_frames(data, height):
    img_full = decode_cpc_sprite(data, ANCHO_BYTES)
    n_frames = img_full.shape[0] // height
    frames = []
    for i in range(n_frames):
        f = img_full[i*height : (i+1)*height, :]
        frames.append(f)
    return frames

def main():
    path_top = os.path.join(INPUT_DIR, FILE_TOP)
    path_bot = os.path.join(INPUT_DIR, FILE_BOT)
    
    print(f"Reading {path_top} and {path_bot}...")
    
    with open(path_top, 'rb') as f: data_t = f.read()
    with open(path_bot, 'rb') as f: data_b = f.read()
    
    frames_top = get_frames(data_t, ALTURA_HALF)
    frames_bot = get_frames(data_b, ALTURA_HALF)
    
    print(f"Frames found: {len(frames_top)}")
    
    # Apply Horizontal Flip to TOP half
    frames_top_fixed = [np.fliplr(f) for f in frames_top]
    
    # Create Visualization
    combined_frames = []
    for t, b in zip(frames_top_fixed, frames_bot):
        combined_frames.append(np.vstack((t, b)))
        
    gallery_top = np.hstack([np.pad(f, ((1,1),(1,1))) for f in frames_top_fixed])
    gallery_bot = np.hstack([np.pad(f, ((1,1),(1,1))) for f in frames_bot])
    gallery_com = np.hstack([np.pad(f, ((1,1),(1,1))) for f in combined_frames])
    
    # Create Colormap
    cmap = ListedColormap(custom_palette_hex)
    norm = BoundaryNorm(range(17), cmap.N)
    
    print(f"Unique pixel values in combined image: {np.unique(gallery_com)}")
    print(f"Palette Colors (First 5): {custom_palette_hex[:5]}")
    
    fig, axes = plt.subplots(3, 1, figsize=(12, 8), facecolor='#202040')
    
    # Show Raw Values using the GAME PALETTE
    axes[0].imshow(gallery_top, cmap=cmap, norm=norm, interpolation='nearest')
    axes[0].set_title(f"TOP HALF ({FILE_TOP}) - Flipped", color='white')
    axes[0].axis('off')
    
    axes[1].imshow(gallery_bot, cmap=cmap, norm=norm, interpolation='nearest')
    axes[1].set_title(f"BOTTOM HALF ({FILE_BOT})", color='white')
    axes[1].axis('off')

    axes[2].imshow(gallery_com, cmap=cmap, norm=norm, interpolation='nearest')
    axes[2].set_title("COMBINED SPRITE (With PALETA0 Colors)", color='white')
    axes[2].axis('off')
    
    plt.tight_layout()
    plt.savefig(OUTPUT_IMG)
    print(f"Saved debug image to {OUTPUT_IMG}")

if __name__ == "__main__":
    main()
