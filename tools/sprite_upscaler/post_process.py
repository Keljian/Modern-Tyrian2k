#!/usr/bin/env python3
"""
post_process.py - Post-processing for upscaled sprites

Enhances upscaled sprites with:
- Edge sharpening to restore crispness
- Slight contrast adjustment
- Pixel art edge preservation
- Optional palette quantization
"""

import argparse
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter, ImageEnhance
from tqdm import tqdm
import json


def sharpen_edges(img: Image.Image, strength: float = 0.3) -> Image.Image:
    """Apply edge sharpening to restore crispness after AI upscaling."""

    # Convert to RGB for processing
    has_alpha = img.mode == 'RGBA'
    if has_alpha:
        alpha = img.split()[3]
        img_rgb = img.convert('RGB')
    else:
        img_rgb = img

    # Apply unsharp mask
    # Radius: how far the sharpening extends (smaller for pixel art)
    # Percent: strength of sharpening
    # Threshold: minimum difference to sharpen (avoid noise)
    sharpened = img_rgb.filter(
        ImageFilter.UnsharpMask(radius=1, percent=int(strength * 100), threshold=3)
    )

    # Restore alpha if present
    if has_alpha:
        sharpened.putalpha(alpha)

    return sharpened


def enhance_contrast(img: Image.Image, factor: float = 1.1) -> Image.Image:
    """Slightly increase contrast to pop colors."""

    has_alpha = img.mode == 'RGBA'
    if has_alpha:
        alpha = img.split()[3]
        img_rgb = img.convert('RGB')
    else:
        img_rgb = img

    # Enhance contrast
    enhancer = ImageEnhance.Contrast(img_rgb)
    enhanced = enhancer.enhance(factor)

    # Restore alpha if present
    if has_alpha:
        enhanced.putalpha(alpha)

    return enhanced


def preserve_pixel_edges(img: Image.Image) -> Image.Image:
    """
    Detect and preserve hard pixel art edges.

    This helps maintain the pixel art aesthetic by ensuring
    that edges remain crisp and aligned to pixel boundaries.
    """

    # Convert to numpy
    img_np = np.array(img)
    has_alpha = img_np.shape[2] == 4

    if has_alpha:
        # Process alpha channel to snap to hard edges
        alpha = img_np[:, :, 3].astype(np.float32)

        # Threshold alpha to remove semi-transparency artifacts
        # This preserves the hard edges of pixel art
        alpha_threshold = 128
        alpha = np.where(alpha > alpha_threshold, 255, 0).astype(np.uint8)

        img_np[:, :, 3] = alpha

    return Image.fromarray(img_np)


def quantize_colors(img: Image.Image, colors: int = 256) -> Image.Image:
    """
    Optionally reduce color palette to maintain pixel art aesthetic.

    Real-ESRGAN can introduce color gradients. This option reduces
    colors back to a limited palette for a more authentic look.
    """

    has_alpha = img.mode == 'RGBA'

    if has_alpha:
        # Quantize RGB, preserve alpha
        alpha = img.split()[3]
        img_rgb = img.convert('RGB')
        quantized = img_rgb.quantize(colors=colors, method=Image.MEDIANCUT)
        quantized = quantized.convert('RGB')
        quantized.putalpha(alpha)
        return quantized
    else:
        quantized = img.quantize(colors=colors, method=Image.MEDIANCUT)
        return quantized.convert('RGB')


def post_process_sprite(img: Image.Image,
                        sharpen: float = 0.3,
                        contrast: float = 1.1,
                        preserve_edges: bool = True,
                        quantize: int = 0) -> Image.Image:
    """Apply all post-processing steps to a sprite."""

    # Step 1: Sharpen edges
    if sharpen > 0:
        img = sharpen_edges(img, sharpen)

    # Step 2: Enhance contrast
    if contrast != 1.0:
        img = enhance_contrast(img, contrast)

    # Step 3: Preserve pixel art edges
    if preserve_edges:
        img = preserve_pixel_edges(img)

    # Step 4: Optional color quantization
    if quantize > 0:
        img = quantize_colors(img, quantize)

    return img


def batch_post_process(input_dir: Path, output_dir: Path,
                       sharpen: float = 0.3,
                       contrast: float = 1.1,
                       preserve_edges: bool = True,
                       quantize: int = 0):
    """Batch post-process all sprites in a directory."""

    output_dir.mkdir(parents=True, exist_ok=True)

    # Find all sprite images
    sprite_files = list(input_dir.glob('*.png'))
    print(f"Found {len(sprite_files)} sprites to post-process")

    processed_sprites = []

    for sprite_file in tqdm(sprite_files, desc="Post-processing sprites"):
        try:
            # Load image
            img = Image.open(sprite_file)

            # Post-process
            processed = post_process_sprite(
                img, sharpen, contrast, preserve_edges, quantize
            )

            # Save
            output_file = output_dir / sprite_file.name
            processed.save(output_file, 'PNG', optimize=True)

            processed_sprites.append({
                'filename': sprite_file.name,
                'size': f"{processed.width}x{processed.height}"
            })

        except Exception as e:
            print(f"\nError processing {sprite_file.name}: {e}")

    # Save metadata
    metadata = {
        'source': str(input_dir),
        'sprite_count': len(processed_sprites),
        'settings': {
            'sharpen': sharpen,
            'contrast': contrast,
            'preserve_edges': preserve_edges,
            'quantize': quantize if quantize > 0 else None
        },
        'sprites': processed_sprites
    }

    metadata_path = output_dir / 'post_process_metadata.json'
    with open(metadata_path, 'w') as f:
        json.dump(metadata, f, indent=2)

    print(f"\nPost-processing complete!")
    print(f"  Processed: {len(processed_sprites)} sprites")
    print(f"  Settings: sharpen={sharpen}, contrast={contrast}, "
          f"preserve_edges={preserve_edges}, quantize={quantize or 'off'}")
    print(f"  Output: {output_dir}")
    print(f"  Metadata: {metadata_path}")


def main():
    parser = argparse.ArgumentParser(
        description='Post-process upscaled sprites for pixel art preservation'
    )
    parser.add_argument('--input', '-i', type=Path, required=True,
                        help='Input directory with upscaled sprites')
    parser.add_argument('--output', '-o', type=Path, required=True,
                        help='Output directory for processed sprites')
    parser.add_argument('--sharpen', '-s', type=float, default=0.3,
                        help='Edge sharpening strength (0.0-1.0, default: 0.3)')
    parser.add_argument('--contrast', '-c', type=float, default=1.1,
                        help='Contrast enhancement (1.0 = no change, default: 1.1)')
    parser.add_argument('--no-edge-preserve', action='store_true',
                        help='Disable pixel edge preservation')
    parser.add_argument('--quantize', '-q', type=int, default=0,
                        help='Reduce to N colors (0 = no quantization)')

    args = parser.parse_args()

    if not args.input.exists():
        print(f"Error: Input directory not found: {args.input}")
        return 1

    batch_post_process(
        args.input,
        args.output,
        sharpen=args.sharpen,
        contrast=args.contrast,
        preserve_edges=not args.no_edge_preserve,
        quantize=args.quantize
    )
    return 0


if __name__ == '__main__':
    exit(main())
