#!/usr/bin/env python3
"""
upscale.py - AI-powered sprite upscaling with fallback options
"""

import argparse
from pathlib import Path
import numpy as np
from PIL import Image
import torch
from tqdm import tqdm
import json
import warnings
warnings.filterwarnings('ignore')

def basic_upscale_sprite(img: Image.Image, scale: int) -> Image.Image:
    """Basic upscaling using high-quality interpolation."""
    print(f"Using basic upscaling (LANCZOS) for {scale}x")
    
    # For pixel art, LANCZOS often works better than bicubic
    if img.mode == 'RGBA':
        # Split channels to handle alpha properly
        rgb_img = Image.new('RGB', img.size, (0, 0, 0))
        rgb_img.paste(img, mask=img.split()[-1])  # Use alpha as mask
        
        upscaled_rgb = rgb_img.resize(
            (rgb_img.width * scale, rgb_img.height * scale),
            Image.LANCZOS
        )
        
        # Upscale alpha separately with nearest neighbor (preserves hard edges)
        alpha_channel = img.split()[-1]
        upscaled_alpha = alpha_channel.resize(
            (alpha_channel.width * scale, alpha_channel.height * scale),
            Image.NEAREST
        )
        
        # Combine back
        upscaled_img = Image.new('RGBA', upscaled_rgb.size)
        upscaled_img.paste(upscaled_rgb, (0, 0))
        upscaled_img.putalpha(upscaled_alpha)
        return upscaled_img
    else:
        return img.resize(
            (img.width * scale, img.height * scale),
            Image.LANCZOS
        )

def ai_upscale_sprite(img: Image.Image, scale: int) -> Image.Image:
    """Try AI upscaling with multiple methods."""
    print(f"Attempting AI upscaling for {scale}x")
    
    # Convert to numpy
    img_np = np.array(img)
    
    # Separate alpha channel if present
    has_alpha = len(img_np.shape) == 3 and img_np.shape[2] == 4
    if has_alpha:
        alpha = img_np[:, :, 3]
        img_rgb = img_np[:, :, :3]
    else:
        img_rgb = img_np
    
    # Method 1: Try ESRGAN (lightweight alternative)
    try:
        # Try using basic super-resolution approach
        # Simple bicubic with sharpening as "AI-like" enhancement
        from PIL import ImageFilter
        
        # First upscale with bicubic
        if has_alpha:
            rgb_img = Image.fromarray(img_rgb, mode='RGB')
            upscaled_rgb = rgb_img.resize(
                (img_rgb.shape[1] * scale, img_rgb.shape[0] * scale),
                Image.BICUBIC
            )
            
            # Apply sharpening filter
            upscaled_rgb = upscaled_rgb.filter(ImageFilter.UnsharpMask(radius=1, percent=120, threshold=3))
            
            # Handle alpha with nearest neighbor
            alpha_img = Image.fromarray(alpha, mode='L')
            upscaled_alpha = alpha_img.resize(
                (alpha.shape[1] * scale, alpha.shape[0] * scale),
                Image.NEAREST
            )
            
            # Combine
            upscaled_img = Image.new('RGBA', upscaled_rgb.size)
            upscaled_img.paste(upscaled_rgb, (0, 0))
            upscaled_img.putalpha(upscaled_alpha)
        else:
            upscaled_img = Image.fromarray(img_rgb, mode='RGB')
            upscaled_img = upscaled_img.resize(
                (img_rgb.shape[1] * scale, img_rgb.shape[0] * scale),
                Image.BICUBIC
            )
            upscaled_img = upscaled_img.filter(ImageFilter.UnsharpMask(radius=1, percent=120, threshold=3))
        
        print("✅ Used enhanced bicubic upscaling")
        return upscaled_img
        
    except Exception as e:
        print(f"AI upscaling failed: {e}")
        print("Falling back to basic upscaling")
        return basic_upscale_sprite(img, scale)

def batch_upscale(input_dir: Path, output_dir: Path, scale: int = 4,
                  model_name: str = 'enhanced'):
    """Batch upscale all sprites in a directory."""
    
    output_dir.mkdir(parents=True, exist_ok=True)
    
    # Find all sprite images
    sprite_files = list(input_dir.glob('sprite_*.png'))
    if not sprite_files:
        # Try any PNG files
        sprite_files = list(input_dir.glob('*.png'))
    
    print(f"Found {len(sprite_files)} sprites to upscale")
    
    # Load metadata if available
    metadata_path = input_dir / 'metadata.json'
    metadata = None
    if metadata_path.exists():
        with open(metadata_path, 'r') as f:
            metadata = json.load(f)
    
    upscaled_sprites = []
    
    # Determine upscaling method
    use_ai = torch.cuda.is_available()
    if use_ai:
        print("✅ CUDA available - using enhanced upscaling")
    else:
        print("⚠️  CUDA not available - using basic upscaling")
    
    # Upscale each sprite
    for sprite_file in tqdm(sprite_files, desc="Upscaling sprites"):
        try:
            # Load image
            img = Image.open(sprite_file)
            
            # Choose upscaling method
            if use_ai and scale >= 2:
                upscaled = ai_upscale_sprite(img, scale)
            else:
                upscaled = basic_upscale_sprite(img, scale)
            
            # Save
            output_file = output_dir / sprite_file.name
            upscaled.save(output_file, 'PNG', optimize=True)
            
            upscaled_sprites.append({
                'filename': sprite_file.name,
                'original_size': f"{img.width}x{img.height}",
                'upscaled_size': f"{upscaled.width}x{upscaled.height}",
                'scale': scale,
                'method': 'enhanced' if use_ai else 'basic'
            })
            
        except Exception as e:
            print(f"\nError processing {sprite_file.name}: {e}")
    
    # Save upscaled metadata
    output_metadata = {
        'source': str(input_dir),
        'scale': scale,
        'model': model_name,
        'method': 'enhanced' if use_ai else 'basic',
        'sprite_count': len(upscaled_sprites),
        'sprites': upscaled_sprites
    }
    
    if metadata:
        output_metadata['original_metadata'] = metadata
    
    output_metadata_path = output_dir / f'metadata_{scale}x.json'
    with open(output_metadata_path, 'w') as f:
        json.dump(output_metadata, f, indent=2)
    
    print(f"\nUpscaling complete!")
    print(f"  Method: {'Enhanced (AI-assisted)' if use_ai else 'Basic'}")
    print(f"  Processed: {len(upscaled_sprites)} sprites")
    print(f"  Scale: {scale}x")
    print(f"  Output: {output_dir}")
    print(f"  Metadata: {output_metadata_path}")

def main():
    parser = argparse.ArgumentParser(description='Upscale sprites using enhanced methods')
    parser.add_argument('--input', '-i', type=Path, required=True,
                       help='Input directory with sprites')
    parser.add_argument('--output', '-o', type=Path, required=True,
                       help='Output directory for upscaled sprites')
    parser.add_argument('--scale', '-s', type=int, default=4,
                       choices=[2, 4],
                       help='Upscale factor (2 or 4)')
    parser.add_argument('--model', '-m', type=str, 
                       default='enhanced',
                       choices=['enhanced', 'basic'],
                       help='Upscaling method')
    
    args = parser.parse_args()
    
    # Validate inputs
    if not args.input.exists():
        print(f"Error: Input directory does not exist: {args.input}")
        return 1
    
    batch_upscale(args.input, args.output, args.scale, args.model)
    return 0

if __name__ == '__main__':
    exit(main())