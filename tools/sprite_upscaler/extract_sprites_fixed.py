#!/usr/bin/env python3
"""
extract_sprites_fixed.py - Fixed sprite extraction for Tyrian .shp files

Based on analysis of actual Tyrian .shp format:
- tyrian.shp: Header with sprite count + offset/size table
- newsh*.shp: Different format (raw sprite data)
- est*.shp: Another format variant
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
        return self.colors[index % 256]


class TyrianSpriteExtractor:
    """Extract sprites from various Tyrian .shp formats."""

    def __init__(self, shp_path: Path, palette: TyrianPalette):
        self.shp_path = shp_path
        self.palette = palette
        self.sprites = []

    def extract_all(self) -> List[Dict[str, Any]]:
        """Extract sprites using format auto-detection."""
        with open(self.shp_path, 'rb') as f:
            data = f.read()
        
        # Detect format and extract accordingly
        if self._is_tyrian_format(data):
            return self._extract_tyrian_format(data)
        elif self._is_newsh_format(data):
            return self._extract_newsh_format(data)
        elif self._is_est_format(data):
            return self._extract_est_format(data)
        else:
            print(f"Unknown format for {self.shp_path.name}")
            return []

    def _is_tyrian_format(self, data: bytes) -> bool:
        """Check if file matches tyrian.shp format."""
        if len(data) < 10:
            return False
        
        # First word is sprite count, should be reasonable
        sprite_count = struct.unpack('<H', data[0:2])[0]
        if sprite_count == 0 or sprite_count > 1000:
            return False
        
        # Check if we have enough data for offset table
        expected_header_size = 2 + (sprite_count * 8)  # count + offset/size pairs
        if len(data) < expected_header_size:
            return False
        
        # Check if offsets look reasonable
        for i in range(min(sprite_count, 5)):
            offset = struct.unpack('<I', data[2 + i*8:2 + i*8 + 4])[0]
            size = struct.unpack('<I', data[2 + i*8 + 4:2 + i*8 + 8])[0]
            if offset >= len(data) or offset < 2:  # Just check it's within file and not at start
                return False
        
        return True

    def _is_newsh_format(self, data: bytes) -> bool:
        """Check if file matches newsh*.shp format."""
        # newsh files appear to be offset tables without sprite count
        # Look for pattern of increasing offsets
        if len(data) < 20:
            return False
        
        # Check first few offsets
        offsets = []
        for i in range(0, min(20, len(data)), 2):
            if i + 2 <= len(data):
                offset = struct.unpack('<H', data[i:i+2])[0]
                offsets.append(offset)
                if len(offsets) >= 5:
                    break
        
        # Check if offsets are increasing
        return len(offsets) >= 3 and all(offsets[i] < offsets[i+1] for i in range(len(offsets)-1))

    def _is_est_format(self, data: bytes) -> bool:
        """Check if file matches est*.shp format."""
        # est files appear to be raw compressed data
        # Look for RLE-like patterns
        if len(data) < 100:
            return False
        
        # Count high bytes (>= 128) which indicate RLE in Tyrian format
        high_bytes = sum(1 for b in data[:100] if b >= 128)
        return high_bytes > 10  # Arbitrary threshold

    def _extract_tyrian_format(self, data: bytes) -> List[Dict[str, Any]]:
        """Extract from tyrian.shp format."""
        sprite_count = struct.unpack('<H', data[0:2])[0]
        print(f"Tyrian format: {sprite_count} sprites")
        
        # Read offset table - second value might be next sprite offset
        offsets = []
        for i in range(sprite_count):
            offset = struct.unpack('<I', data[2 + i*8:2 + i*8 + 4])[0]
            next_offset = struct.unpack('<I', data[2 + i*8 + 4:2 + i*8 + 8])[0]
            offsets.append((offset, next_offset))
        
        sprites = []
        for i, (offset, next_offset) in enumerate(offsets):
            # Calculate size as difference to next offset, or to end of file
            if i < sprite_count - 1:
                next_sprite_offset = offsets[i + 1][0]
                size = next_sprite_offset - offset
            else:
                size = len(data) - offset
            
            try:
                sprite = self._extract_sprite_data(data, offset, size, i)
                if sprite:
                    sprites.append(sprite)
                    print(f"  Sprite {i}: {sprite['width']}x{sprite['height']} at offset {offset:06x} (size: {size})")
            except Exception as e:
                print(f"  Failed to extract sprite {i}: {e}")
        
        return sprites

    def _extract_newsh_format(self, data: bytes) -> List[Dict[str, Any]]:
        """Extract from newsh*.shp format."""
        print("NewSH format: extracting from offset table")
        
        # Parse offset table
        offsets = []
        pos = 0
        while pos + 2 <= len(data):
            offset = struct.unpack('<H', data[pos:pos+2])[0]
            offsets.append(offset)
            pos += 2
            if len(offsets) > 100:  # Safety limit
                break
        
        sprites = []
        for i, offset in enumerate(offsets[:-1]):  # Skip last entry
            next_offset = offsets[i + 1] if i + 1 < len(offsets) else len(data)
            size = next_offset - offset
            
            if offset < len(data) and size > 0:
                try:
                    sprite = self._extract_sprite_data(data, offset, size, i)
                    if sprite:
                        sprites.append(sprite)
                        print(f"  Sprite {i}: {sprite['width']}x{sprite['height']} at offset {offset:06x}")
                except Exception as e:
                    print(f"  Failed to extract sprite {i}: {e}")
        
        return sprites

    def _extract_est_format(self, data: bytes) -> List[Dict[str, Any]]:
        """Extract from est*.shp format (raw RLE data)."""
        print("EST format: treating as single sprite")
        
        # Try to decode as RLE sprite
        try:
            sprite = self._decode_rle_sprite(data, 0)
            if sprite:
                return [sprite]
        except Exception as e:
            print(f"  Failed to decode EST sprite: {e}")
        
        return []

    def _extract_sprite_data(self, data: bytes, offset: int, size: int, index: int) -> Optional[Dict[str, Any]]:
        """Extract a single sprite from raw data."""
        if offset >= len(data):
            return None
        
        sprite_data = data[offset:offset + size]
        
        # Try different extraction methods
        methods = [
            self._try_headered_sprite,
            self._try_raw_32x32,
            self._try_raw_16x16,
            self._decode_rle_sprite
        ]
        
        for method in methods:
            try:
                result = method(sprite_data, offset)
                if result:
                    result['index'] = index
                    result['offset'] = offset
                    result['size'] = size
                    return result
            except:
                continue
        
        return None

    def _try_headered_sprite(self, data: bytes, offset: int) -> Optional[Dict[str, Any]]:
        """Try extracting sprite with explicit width/height header."""
        if len(data) < 4:
            return None
        
        width = struct.unpack('<H', data[0:2])[0]
        height = struct.unpack('<H', data[2:4])[0]
        
        if not (1 <= width <= 320 and 1 <= height <= 200):
            return None
        
        pixel_data = data[4:]
        if len(pixel_data) < width * height:
            return None
        
        # Raw pixel data
        pixels = list(pixel_data[:width * height])
        image = self._pixels_to_image(pixels, width, height)
        
        return {
            'width': width,
            'height': height,
            'image': image,
            'format': 'headered'
        }

    def _try_raw_32x32(self, data: bytes, offset: int) -> Optional[Dict[str, Any]]:
        """Try extracting as 32x32 raw sprite."""
        if len(data) < 1024:
            return None
        
        width, height = 32, 32
        pixels = list(data[:1024])
        image = self._pixels_to_image(pixels, width, height)
        
        return {
            'width': width,
            'height': height,
            'image': image,
            'format': 'raw_32x32'
        }

    def _try_raw_16x16(self, data: bytes, offset: int) -> Optional[Dict[str, Any]]:
        """Try extracting as 16x16 raw sprite."""
        if len(data) < 256:
            return None
        
        width, height = 16, 16
        pixels = list(data[:256])
        image = self._pixels_to_image(pixels, width, height)
        
        return {
            'width': width,
            'height': height,
            'image': image,
            'format': 'raw_16x16'
        }

    def _decode_rle_sprite(self, data: bytes, offset: int) -> Optional[Dict[str, Any]]:
        """Try decoding as RLE-compressed sprite."""
        if len(data) < 10:
            return None
        
        # Try common dimensions
        for width, height in [(32, 32), (16, 16), (64, 64), (8, 8)]:
            try:
                pixels = self._decode_rle_data(data, width * height)
                if len(pixels) == width * height:
                    image = self._pixels_to_image(pixels, width, height)
                    return {
                        'width': width,
                        'height': height,
                        'image': image,
                        'format': f'rle_{width}x{height}'
                    }
            except:
                continue
        
        return None

    def _decode_rle_data(self, data: bytes, expected_pixels: int) -> List[int]:
        """Decode RLE data similar to original extractor."""
        pixels = []
        pos = 0
        
        while len(pixels) < expected_pixels and pos < len(data):
            byte = data[pos]
            pos += 1
            
            if byte >= 128:  # RLE run
                count = byte - 128
                if pos >= len(data):
                    break
                color = data[pos]
                pos += 1
                pixels.extend([color] * count)
            else:  # Literal run
                count = byte
                for _ in range(count):
                    if pos >= len(data):
                        break
                    pixels.append(data[pos])
                    pos += 1
        
        return pixels[:expected_pixels]

    def _pixels_to_image(self, pixels: List[int], width: int, height: int) -> Image.Image:
        """Convert pixel indices to PIL Image."""
        img = Image.new('RGBA', (width, height), (0, 0, 0, 0))
        img_pixels = img.load()
        
        for y in range(height):
            for x in range(width):
                idx = y * width + x
                if idx < len(pixels):
                    color = self.palette.get_color(pixels[idx])
                    img_pixels[x, y] = color
        
        return img


def main():
    parser = argparse.ArgumentParser(description='Extract sprites from Tyrian .shp files')
    parser.add_argument('shp_file', help='Path to .shp file')
    parser.add_argument('-p', '--palette', default='Tyriandata/palette.dat', help='Palette file path')
    parser.add_argument('-o', '--output', default='extracted_sprites', help='Output directory')
    parser.add_argument('-v', '--verbose', action='store_true', help='Verbose output')
    
    args = parser.parse_args()
    
    shp_path = Path(args.shp_file)
    palette_path = Path(args.palette)
    output_dir = Path(args.output)
    
    if not shp_path.exists():
        print(f"Error: {shp_path} not found")
        return 1
    
    if not palette_path.exists():
        print(f"Error: {palette_path} not found")
        return 1
    
    # Load palette
    palette = TyrianPalette(palette_path)
    
    # Extract sprites
    extractor = TyrianSpriteExtractor(shp_path, palette)
    sprites = extractor.extract_all()
    
    if not sprites:
        print(f"No sprites extracted from {shp_path.name}")
        return 1
    
    print(f"Extracted {len(sprites)} sprites from {shp_path.name}")
    
    # Create output directory
    output_dir.mkdir(exist_ok=True)
    
    # Save sprites
    metadata = {
        'source_file': shp_path.name,
        'sprite_count': len(sprites),
        'sprites': []
    }
    
    for sprite in sprites:
        filename = f"{shp_path.stem}_sprite_{sprite['index']:03d}.png"
        filepath = output_dir / filename
        
        sprite['image'].save(filepath)
        
        sprite_info = {
            'index': sprite['index'],
            'filename': filename,
            'width': sprite['width'],
            'height': sprite['height'],
            'offset': hex(sprite['offset']),
            'size': sprite['size'],
            'format': sprite.get('format', 'unknown')
        }
        metadata['sprites'].append(sprite_info)
        
        if args.verbose:
            print(f"  Saved {filename} ({sprite['width']}x{sprite['height']})")
    
    # Save metadata
    metadata_path = output_dir / f"{shp_path.stem}_metadata.json"
    with open(metadata_path, 'w') as f:
        json.dump(metadata, f, indent=2)
    
    print(f"Metadata saved to {metadata_path}")
    return 0


if __name__ == '__main__':
    exit(main())