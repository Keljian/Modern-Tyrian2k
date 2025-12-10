#!/usr/bin/env python3
"""
extract_sprites.py - Extract sprites from Tyrian data files

Tyrian stores sprites in .shp files with a custom format:
- Header with sprite count and offsets
- Each sprite has width, height, and pixel data
- Palette data in palette.dat
"""

import argparse
import struct
from pathlib import Path
from typing import List, Tuple, Optional, Dict, Any
from PIL import Image
import json


class TyrianPalette:
    """Load and manage Tyrian's 256-color palette."""

    def __init__(self, palette_path: Path):
        self.colors = []
        self.load(palette_path)

    def load(self, path: Path):
        """Load palette from palette.dat."""
        with open(path, 'rb') as f:
            # Tyrian palette is 768 bytes (256 colors * 3 RGB bytes)
            # Each component is 0-63, needs to be scaled to 0-255
            for i in range(256):
                r = struct.unpack('B', f.read(1))[0]
                g = struct.unpack('B', f.read(1))[0]
                b = struct.unpack('B', f.read(1))[0]

                # Scale 6-bit (0-63) to 8-bit (0-255)
                r = (r * 255) // 63
                g = (g * 255) // 63
                b = (b * 255) // 63

                self.colors.append((r, g, b, 255))  # RGBA

    def get_color(self, index: int) -> Tuple[int, int, int, int]:
        """Get RGBA color for palette index."""
        if index == 0:  # Color 0 is transparent
            return (0, 0, 0, 0)
        return self.colors[index]


class SpriteSheet:
    """Extract sprites from Tyrian .shp files."""

    def __init__(self, shp_path: Path, palette: TyrianPalette):
        self.path = shp_path
        self.palette = palette
        self.sprites = []
        self.load()

    def load(self):
        """Load sprite sheet from .shp file."""
        with open(self.path, 'rb') as f:
            data = f.read()

        # Tyrian .shp format:
        # First 2 bytes: sprite count (little-endian)
        sprite_count = struct.unpack('<H', data[0:2])[0]

        # Next sprite_count * 4 bytes: offsets to each sprite
        offsets = []
        for i in range(sprite_count):
            offset = struct.unpack('<I', data[2 + i*4:2 + i*4 + 4])[0]
            offsets.append(offset)

        # Extract each sprite
        for i, offset in enumerate(offsets):
            try:
                sprite = self.extract_sprite(data, offset, i)
                if sprite:
                    self.sprites.append(sprite)
            except Exception as e:
                print(f"Warning: Failed to extract sprite {i} from {self.path.name}: {e}")

    def extract_sprite(self, data: bytes, offset: int, index: int) -> Optional[Dict[str, Any]]:
        """Extract a single sprite at the given offset."""
        if offset >= len(data):
            return None

        # Sprite header (at offset):
        # 2 bytes: width
        # 2 bytes: height
        width = struct.unpack('<H', data[offset:offset+2])[0]
        height = struct.unpack('<H', data[offset+2:offset+4])[0]

        if width == 0 or height == 0 or width > 320 or height > 200:
            return None

        # Pixel data starts after header
        pixel_offset = offset + 4

        # Create image
        img = Image.new('RGBA', (width, height), (0, 0, 0, 0))
        pixels = img.load()

        # Read pixel data (run-length encoded)
        x, y = 0, 0
        pos = pixel_offset

        while y < height and pos < len(data):
            # Read byte
            byte = data[pos]
            pos += 1

            if byte == 255:  # End of line marker
                x = 0
                y += 1
            elif byte >= 128:  # RLE: repeat next color
                count = byte - 128
                if pos >= len(data):
                    break
                color_idx = data[pos]
                pos += 1

                for _ in range(count):
                    if x < width and y < height:
                        color = self.palette.get_color(color_idx)
                        if color:
                            pixels[x, y] = color
                        x += 1
            else:  # Literal pixels
                count = byte
                for _ in range(count):
                    if pos >= len(data):
                        break
                    if x < width and y < height:
                        color_idx = data[pos]
                        color = self.palette.get_color(color_idx)
                        if color:
                            pixels[x, y] = color
                        x += 1
                    pos += 1

        return {
            'index': index,
            'image': img,
            'width': width,
            'height': height,
            'sheet': self.path.stem
        }

    def save_sprites(self, output_dir: Path, prefix: str = ""):
        """Save all sprites as individual PNG files."""
        output_dir.mkdir(parents=True, exist_ok=True)

        saved_sprites = []
        for sprite in self.sprites:
            filename = f"{prefix}{sprite['sheet']}_{sprite['index']:04d}.png"
            filepath = output_dir / filename
            sprite['image'].save(filepath, 'PNG')

            saved_sprites.append({
                'filename': filename,
                'sheet': sprite['sheet'],
                'index': sprite['index'],
                'width': sprite['width'],
                'height': sprite['height']
            })

        return saved_sprites


def extract_all_sprites(tyrian_data_path: Path, output_dir: Path):
    """Extract all sprites from Tyrian data directory."""

    # Load palette
    palette_path = tyrian_data_path / 'palette.dat'
    if not palette_path.exists():
        raise FileNotFoundError(f"Palette not found: {palette_path}")

    print(f"Loading palette from: {palette_path}")
    palette = TyrianPalette(palette_path)

    # Find all .shp files
    shp_files = list(tyrian_data_path.glob('*.shp'))
    print(f"Found {len(shp_files)} sprite sheets")

    all_sprites = []

    for shp_file in sorted(shp_files):
        print(f"Processing: {shp_file.name}")

        try:
            sheet = SpriteSheet(shp_file, palette)
            print(f"  Extracted {len(sheet.sprites)} sprites")

            sprites = sheet.save_sprites(output_dir, prefix="sprite_")
            all_sprites.extend(sprites)
        except Exception as e:
            print(f"  Error: {e}")

    # Save metadata
    metadata = {
        'source': str(tyrian_data_path),
        'sprite_count': len(all_sprites),
        'sheets': len(shp_files),
        'sprites': all_sprites
    }

    metadata_path = output_dir / 'metadata.json'
    with open(metadata_path, 'w') as f:
        json.dump(metadata, f, indent=2)

    print(f"\nExtraction complete!")
    print(f"  Total sprites: {len(all_sprites)}")
    print(f"  Output directory: {output_dir}")
    print(f"  Metadata: {metadata_path}")

    return all_sprites


def main():
    parser = argparse.ArgumentParser(description='Extract sprites from Tyrian data files')
    parser.add_argument('--input', '-i', type=Path, required=True,
                        help='Path to Tyrian data directory (containing .shp files)')
    parser.add_argument('--output', '-o', type=Path, default=Path('extracted'),
                        help='Output directory for extracted sprites')

    args = parser.parse_args()

    if not args.input.exists():
        print(f"Error: Input directory not found: {args.input}")
        return 1

    extract_all_sprites(args.input, args.output)
    return 0


if __name__ == '__main__':
    exit(main())
