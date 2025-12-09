#!/usr/bin/env python3
"""
upscale.py - AI-based sprite upscaling using Real-ESRGAN

Upscales extracted Tyrian sprites using Real-ESRGAN for high-quality results
while preserving pixel art characteristics.
"""

import argparse
from pathlib import Path
import numpy as np
from PIL import Image
import torch
from tqdm import tqdm
import json


def setup_realesrgan(model_name: str = 'RealESRGAN_x4plus', device: str = None):
    """Initialize Real-ESRGAN model."""
    try:
        from basicsr.archs.rrdbnet_arch import RRDBNet
        from realesrgan import RealESRGANer
    except ImportError:
        raise ImportError(
            "Real-ESRGAN not installed. Run: pip install realesrgan basicsr"
        )

    # Auto-detect device
    if device is None:
        device = 'cuda' if torch.cuda.is_available() else 'cpu'

    print(f"Using device: {device}")

    # Model configuration
    if model_name == 'RealESRGAN_x4plus':
        model = RRDBNet(num_in_ch=3, num_out_ch=3, num_feat=64,
                       num_block=23, num_grow_ch=32, scale=4)
        netscale = 4
        model_path = 'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.1.0/RealESRGAN_x4plus.pth'
    elif model_name == 'RealESRGAN_x2plus':
        model = RRDBNet(num_in_ch=3, num_out_ch=3, num_feat=64,
                       num_block=23, num_grow_ch=32, scale=2)
        netscale = 2
        model_path = 'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.1/RealESRGAN_x2plus.pth'
    else:
        raise ValueError(f"Unknown model: {model_name}")

    # Initialize upsampler
    upsampler = RealESRGANer(
        scale=netscale,
        model_path=model_path,
        model=model,
        tile=0,  # No tiling for small sprites
        tile_pad=10,
        pre_pad=0,
        half=True if device == 'cuda' else False,
        device=device
    )

    return upsampler, netscale


def upscale_sprite(upsampler, image: Image.Image, scale: int) -> Image.Image:
    """Upscale a single sprite image."""

    # Convert to numpy array
    img_np = np.array(image)

    # Separate alpha channel if present
    has_alpha = img_np.shape[2] == 4
    if has_alpha:
        alpha = img_np[:, :, 3]
        img_rgb = img_np[:, :, :3]
    else:
        img_rgb = img_np

    # Upscale RGB
    try:
        output_rgb, _ = upsampler.enhance(img_rgb, outscale=scale)
    except Exception as e:
        print(f"Warning: Upscaling failed, using simple resize: {e}")
        output_rgb = np.array(Image.fromarray(img_rgb).resize(
            (img_rgb.shape[1] * scale, img_rgb.shape[0] * scale),
            Image.LANCZOS
        ))

    # Upscale alpha channel separately (nearest neighbor for sharp edges)
    if has_alpha:
        alpha_img = Image.fromarray(alpha, mode='L')
        alpha_upscaled = alpha_img.resize(
            (alpha.shape[1] * scale, alpha.shape[0] * scale),
            Image.NEAREST  # Preserve hard edges
        )
        alpha_np = np.array(alpha_upscaled)

        # Combine RGB and alpha
        output_rgba = np.dstack([output_rgb, alpha_np])
        return Image.fromarray(output_rgba, mode='RGBA')
    else:
        return Image.fromarray(output_rgb, mode='RGB')


def batch_upscale(input_dir: Path, output_dir: Path, scale: int = 4,
                  model_name: str = 'RealESRGAN_x4plus'):
    """Batch upscale all sprites in a directory."""

    output_dir.mkdir(parents=True, exist_ok=True)

    # Setup model
    print("Initializing Real-ESRGAN...")
    upsampler, netscale = setup_realesrgan(model_name)

    if netscale != scale:
        print(f"Warning: Model scale ({netscale}) != requested scale ({scale})")
        print(f"Using model scale: {netscale}")
        scale = netscale

    # Find all sprite images
    sprite_files = list(input_dir.glob('sprite_*.png'))
    print(f"Found {len(sprite_files)} sprites to upscale")

    # Load metadata if available
    metadata_path = input_dir / 'metadata.json'
    metadata = None
    if metadata_path.exists():
        with open(metadata_path, 'r') as f:
            metadata = json.load(f)

    upscaled_sprites = []

    # Upscale each sprite
    for sprite_file in tqdm(sprite_files, desc="Upscaling sprites"):
        try:
            # Load image
            img = Image.open(sprite_file)

            # Upscale
            upscaled = upscale_sprite(upsampler, img, scale)

            # Save
            output_file = output_dir / sprite_file.name
            upscaled.save(output_file, 'PNG', optimize=True)

            upscaled_sprites.append({
                'filename': sprite_file.name,
                'original_size': f"{img.width}x{img.height}",
                'upscaled_size': f"{upscaled.width}x{upscaled.height}",
                'scale': scale
            })

        except Exception as e:
            print(f"\nError processing {sprite_file.name}: {e}")

    # Save upscaled metadata
    output_metadata = {
        'source': str(input_dir),
        'scale': scale,
        'model': model_name,
        'sprite_count': len(upscaled_sprites),
        'sprites': upscaled_sprites
    }

    if metadata:
        output_metadata['original_metadata'] = metadata

    output_metadata_path = output_dir / f'metadata_{scale}x.json'
    with open(output_metadata_path, 'w') as f:
        json.dump(output_metadata, f, indent=2)

    print(f"\nUpscaling complete!")
    print(f"  Processed: {len(upscaled_sprites)} sprites")
    print(f"  Scale: {scale}x")
    print(f"  Output: {output_dir}")
    print(f"  Metadata: {output_metadata_path}")


def main():
    parser = argparse.ArgumentParser(description='Upscale sprites using Real-ESRGAN')
    parser.add_argument('--input', '-i', type=Path, required=True,
                        help='Input directory with extracted sprites')
    parser.add_argument('--output', '-o', type=Path, required=True,
                        help='Output directory for upscaled sprites')
    parser.add_argument('--scale', '-s', type=int, default=4,
                        choices=[2, 4], help='Upscaling factor (2 or 4)')
    parser.add_argument('--model', '-m', type=str,
                        default='RealESRGAN_x4plus',
                        choices=['RealESRGAN_x2plus', 'RealESRGAN_x4plus'],
                        help='Model to use')
    parser.add_argument('--device', '-d', type=str,
                        choices=['cuda', 'cpu'], default=None,
                        help='Device to use (auto-detect if not specified)')

    args = parser.parse_args()

    if not args.input.exists():
        print(f"Error: Input directory not found: {args.input}")
        return 1

    # Set device globally
    if args.device:
        import os
        os.environ['CUDA_VISIBLE_DEVICES'] = '0' if args.device == 'cuda' else ''

    batch_upscale(args.input, args.output, args.scale, args.model)
    return 0


if __name__ == '__main__':
    exit(main())
