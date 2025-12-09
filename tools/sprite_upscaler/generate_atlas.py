#!/usr/bin/env python3
"""
generate_atlas.py - Pack sprites into texture atlas

Creates optimized texture atlases from upscaled sprites using
a rectangle packing algorithm with power-of-2 dimensions.
"""

import argparse
from pathlib import Path
from typing import List, Tuple, Optional
import json
from PIL import Image
from tqdm import tqdm


class Rect:
    """Rectangle for packing algorithm."""

    def __init__(self, x: int, y: int, w: int, h: int):
        self.x = x
        self.y = y
        self.w = w
        self.h = h

    def __repr__(self):
        return f"Rect({self.x}, {self.y}, {self.w}, {self.h})"


class Node:
    """Binary tree node for rectangle packing."""

    def __init__(self, x: int, y: int, w: int, h: int):
        self.rect = Rect(x, y, w, h)
        self.left = None
        self.right = None
        self.filled = False

    def insert(self, w: int, h: int) -> Optional['Node']:
        """Insert a rectangle into the tree."""

        if self.left or self.right:
            # Not a leaf, try children
            new_node = self.left.insert(w, h) if self.left else None
            if new_node:
                return new_node
            return self.right.insert(w, h) if self.right else None

        # Leaf node
        if self.filled:
            return None

        # Check if fits
        if w > self.rect.w or h > self.rect.h:
            return None

        # Perfect fit
        if w == self.rect.w and h == self.rect.h:
            self.filled = True
            return self

        # Split node
        dw = self.rect.w - w
        dh = self.rect.h - h

        if dw > dh:
            # Split horizontally
            self.left = Node(self.rect.x, self.rect.y, w, self.rect.h)
            self.right = Node(self.rect.x + w, self.rect.y, dw, self.rect.h)
        else:
            # Split vertically
            self.left = Node(self.rect.x, self.rect.y, self.rect.w, h)
            self.right = Node(self.rect.x, self.rect.y + h, self.rect.w, dh)

        return self.left.insert(w, h)


class AtlasPacker:
    """Pack sprites into texture atlas using binary tree packing."""

    def __init__(self, max_size: int = 8192, padding: int = 2):
        self.max_size = max_size
        self.padding = padding
        self.sprites = []

    def add_sprite(self, name: str, image: Image.Image):
        """Add a sprite to be packed."""
        self.sprites.append({
            'name': name,
            'image': image,
            'width': image.width,
            'height': image.height
        })

    def pack(self) -> Tuple[Image.Image, dict]:
        """Pack all sprites into an atlas."""

        if not self.sprites:
            raise ValueError("No sprites to pack")

        # Sort sprites by height (descending) for better packing
        sorted_sprites = sorted(
            self.sprites,
            key=lambda s: (s['height'], s['width']),
            reverse=True
        )

        # Try increasing power-of-2 sizes until everything fits
        for atlas_size in [512, 1024, 2048, 4096, 8192]:
            if atlas_size > self.max_size:
                break

            packed = self._try_pack(sorted_sprites, atlas_size)
            if packed:
                return packed

        raise RuntimeError(f"Could not fit all sprites into atlas (max size: {self.max_size})")

    def _try_pack(self, sprites: List[dict], atlas_size: int) -> Optional[Tuple[Image.Image, dict]]:
        """Try to pack sprites into atlas of given size."""

        # Create root node
        root = Node(0, 0, atlas_size, atlas_size)

        # Try to pack each sprite
        placements = []
        for sprite in sprites:
            # Add padding
            w = sprite['width'] + self.padding * 2
            h = sprite['height'] + self.padding * 2

            node = root.insert(w, h)
            if not node:
                return None  # Doesn't fit

            placements.append({
                'sprite': sprite,
                'x': node.rect.x + self.padding,
                'y': node.rect.y + self.padding
            })

        # All sprites fit! Create atlas
        atlas = Image.new('RGBA', (atlas_size, atlas_size), (0, 0, 0, 0))

        sprite_data = {}
        for placement in placements:
            sprite = placement['sprite']
            x = placement['x']
            y = placement['y']

            # Paste sprite into atlas
            atlas.paste(sprite['image'], (x, y))

            # Record placement
            sprite_data[sprite['name']] = {
                'x': x,
                'y': y,
                'width': sprite['width'],
                'height': sprite['height']
            }

        metadata = {
            'atlas_size': atlas_size,
            'padding': self.padding,
            'sprite_count': len(sprites),
            'sprites': sprite_data
        }

        return atlas, metadata


def generate_atlas(input_dir: Path, output_path: Path,
                   max_size: int = 8192, padding: int = 2):
    """Generate texture atlas from sprites in directory."""

    # Find all sprite images
    sprite_files = sorted(input_dir.glob('*.png'))
    if not sprite_files:
        print(f"Error: No PNG files found in {input_dir}")
        return

    print(f"Found {len(sprite_files)} sprites")
    print(f"Max atlas size: {max_size}x{max_size}")
    print(f"Padding: {padding}px")

    # Create packer
    packer = AtlasPacker(max_size=max_size, padding=padding)

    # Load and add sprites
    print("Loading sprites...")
    for sprite_file in tqdm(sprite_files):
        try:
            img = Image.open(sprite_file)
            packer.add_sprite(sprite_file.stem, img)
        except Exception as e:
            print(f"\nWarning: Failed to load {sprite_file.name}: {e}")

    # Pack sprites
    print("Packing atlas...")
    atlas, metadata = packer.pack()

    # Save atlas
    print(f"Saving atlas: {output_path}")
    atlas.save(output_path, 'PNG', optimize=True)

    # Save metadata
    metadata_path = output_path.with_suffix('.json')
    with open(metadata_path, 'w') as f:
        json.dump(metadata, f, indent=2)

    # Print statistics
    atlas_size = metadata['atlas_size']
    sprite_count = metadata['sprite_count']
    total_sprite_area = sum(
        s['width'] * s['height']
        for s in metadata['sprites'].values()
    )
    atlas_area = atlas_size * atlas_size
    usage = (total_sprite_area / atlas_area) * 100

    print(f"\nAtlas generation complete!")
    print(f"  Atlas size: {atlas_size}x{atlas_size}")
    print(f"  Sprites packed: {sprite_count}")
    print(f"  Space usage: {usage:.1f}%")
    print(f"  Output: {output_path}")
    print(f"  Metadata: {metadata_path}")


def main():
    parser = argparse.ArgumentParser(description='Generate sprite texture atlas')
    parser.add_argument('--input', '-i', type=Path, required=True,
                        help='Input directory with sprites')
    parser.add_argument('--output', '-o', type=Path, required=True,
                        help='Output atlas PNG file')
    parser.add_argument('--max-size', '-m', type=int, default=8192,
                        help='Maximum atlas size (default: 8192)')
    parser.add_argument('--padding', '-p', type=int, default=2,
                        help='Padding between sprites in pixels (default: 2)')

    args = parser.parse_args()

    if not args.input.exists():
        print(f"Error: Input directory not found: {args.input}")
        return 1

    generate_atlas(args.input, args.output, args.max_size, args.padding)
    return 0


if __name__ == '__main__':
    exit(main())
