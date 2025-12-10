#!/usr/bin/env python3
"""
pack_assets.py - Pack sprites into optimized binary format
"""

import argparse
import json
import struct
import zlib
from pathlib import Path
from PIL import Image

# PAK file format:
# Header (16 bytes):
#   - Magic: "TYPK" (4 bytes)
#   - Version: uint32
#   - Sprite count: uint32  
#   - Reserved: uint32
# Table of Contents (variable):
#   - For each sprite:
#     - Name length: uint16
#     - Name: bytes
#     - Data offset: uint64
#     - Data size: uint32
#     - Width: uint16
#     - Height: uint16
#     - Original width: uint16
#     - Original height: uint16
# Compressed image data (variable)

MAGIC = b'TYPK'
VERSION = 1

def pack_assets(atlas_path: Path, metadata_path: Path, output_path: Path):
    """Pack atlas and metadata into binary format."""
    
    # Load metadata
    with open(metadata_path, 'r') as f:
        metadata = json.load(f)
    
    # Load atlas
    atlas = Image.open(atlas_path)
    
    sprites = metadata.get('sprites', {})
    
    # Build TOC and extract sprite data
    toc_entries = []
    sprite_data = []
    current_offset = 0
    
    for name, info in sprites.items():
        # Extract sprite region from atlas
        x, y = info['x'], info['y']
        w, h = info['width'], info['height']
        sprite_img = atlas.crop((x, y, x + w, y + h))
        
        # Convert to RGBA bytes and compress
        raw_data = sprite_img.tobytes('raw', 'RGBA')
        compressed = zlib.compress(raw_data, level=9)
        
        toc_entries.append({
            'name': name,
            'offset': current_offset,
            'size': len(compressed),
            'width': w,
            'height': h,
            'original_width': info.get('original_width', w),
            'original_height': info.get('original_height', h)
        })
        
        sprite_data.append(compressed)
        current_offset += len(compressed)
    
    # Calculate TOC size
    toc_size = 0
    for entry in toc_entries:
        toc_size += 2 + len(entry['name'].encode('utf-8'))  # name length + name
        toc_size += 8 + 4 + 2 + 2 + 2 + 2  # offset, size, w, h, orig_w, orig_h
    
    # Write PAK file
    with open(output_path, 'wb') as f:
        # Header
        f.write(MAGIC)
        f.write(struct.pack('<I', VERSION))
        f.write(struct.pack('<I', len(sprites)))
        f.write(struct.pack('<I', 0))  # Reserved
        
        # Adjust offsets to account for header + TOC
        data_start = 16 + toc_size
        
        # TOC
        for entry in toc_entries:
            name_bytes = entry['name'].encode('utf-8')
            f.write(struct.pack('<H', len(name_bytes)))
            f.write(name_bytes)
            f.write(struct.pack('<Q', data_start + entry['offset']))
            f.write(struct.pack('<I', entry['size']))
            f.write(struct.pack('<H', entry['width']))
            f.write(struct.pack('<H', entry['height']))
            f.write(struct.pack('<H', entry['original_width']))
            f.write(struct.pack('<H', entry['original_height']))
        
        # Sprite data
        for data in sprite_data:
            f.write(data)
    
    # Print stats
    total_raw = sum(e['width'] * e['height'] * 4 for e in toc_entries)
    total_compressed = sum(len(d) for d in sprite_data)
    ratio = (1 - total_compressed / total_raw) * 100 if total_raw > 0 else 0
    
    print(f"Packed {len(sprites)} sprites to: {output_path}")
    print(f"  Raw size: {total_raw / 1024 / 1024:.2f} MB")
    print(f"  Compressed: {total_compressed / 1024 / 1024:.2f} MB")
    print(f"  Compression ratio: {ratio:.1f}%")

def main():
    parser = argparse.ArgumentParser(description='Pack sprites into binary format')
    parser.add_argument('--atlas', '-a', type=Path, required=True)
    parser.add_argument('--metadata', '-m', type=Path, required=True)
    parser.add_argument('--output', '-o', type=Path, default=Path('sprites.pak'))
    args = parser.parse_args()
    
    pack_assets(args.atlas, args.metadata, args.output)

if __name__ == '__main__':
    main()