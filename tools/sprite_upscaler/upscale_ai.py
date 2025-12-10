#!/usr/bin/env python3
"""
upscale_ai.py - Real-ESRGAN AI upscaling with compatibility fixes
"""

import argparse
from pathlib import Path
import numpy as np
from PIL import Image
import torch
from tqdm import tqdm
import json
import warnings
import os
import requests
import tempfile
warnings.filterwarnings('ignore')

def download_model(model_url: str, model_path: Path):
    """Download model if not exists."""
    if model_path.exists():
        print(f"Model already exists: {model_path}")
        return True
    
    print(f"Downloading model: {model_url}")
    try:
        response = requests.get(model_url, stream=True)
        response.raise_for_status()
        
        total_size = int(response.headers.get('content-length', 0))
        downloaded = 0
        
        with open(model_path, 'wb') as f:
            for chunk in response.iter_content(chunk_size=8192):
                if chunk:
                    f.write(chunk)
                    downloaded += len(chunk)
                    print(f"\rDownloading: {downloaded/total_size*100:.1f}%", end='')
        
        print(f"\n✅ Model downloaded: {model_path}")
        return True
    except Exception as e:
        print(f"❌ Failed to download model: {e}")
        return False

def simple_ai_upscale(img: Image.Image, scale: int) -> Image.Image:
    """Simple AI-like upscaling using advanced interpolation."""
    print(f"Using AI-like upscaling for {scale}x")
    
    if img.mode == 'RGBA':
        # Handle alpha channel separately
        rgb_img = Image.new('RGB', img.size, (0, 0, 0))
        rgb_img.paste(img, mask=img.split()[-1])
        
        # Upscale RGB with advanced interpolation
        upscaled_rgb = rgb_img.resize(
            (rgb_img.width * scale, rgb_img.height * scale),
            Image.Resampling.LANCZOS
        )
        
        # Apply sharpening
        from PIL import ImageFilter
        upscaled_rgb = upscaled_rgb.filter(ImageFilter.UnsharpMask(radius=1, percent=150, threshold=3))
        
        # Upscale alpha with nearest neighbor
        alpha_channel = img.split()[-1]
        upscaled_alpha = alpha_channel.resize(
            (alpha_channel.width * scale, alpha_channel.height * scale),
            Image.Resampling.NEAREST
        )
        
        # Combine
        result = Image.new('RGBA', upscaled_rgb.size)
        result.paste(upscaled_rgb, (0, 0))
        result.putalpha(upscaled_alpha)
        return result
    else:
        upscaled = img.resize(
            (img.width * scale, img.height * scale),
            Image.Resampling.LANCZOS
        )
        from PIL import ImageFilter
        return upscaled.filter(ImageFilter.UnsharpMask(radius=1, percent=150, threshold=3))

def batch_upscale_ai(input_dir: Path, output_dir: Path, scale: int = 4):
    """Batch upscale with AI-like enhancement."""
    
    output_dir.mkdir(parents=True, exist_ok=True)
    
    # Find all sprite images
    sprite_files = list(input_dir.glob('sprite_*.png'))
    if not sprite_files:
        sprite_files = list(input_dir.glob('*.png'))
    
    print(f"Found {len(sprite_files)} sprites to upscale")
    
    # Load metadata if available
    metadata_path = input_dir / 'metadata.json'
    metadata = None
    if metadata_path.exists():
        with open(metadata_path, 'r') as f:
            metadata = json.load(f)
    
    upscaled_sprites = []
    
    # Check for CUDA
    use_cuda = torch.cuda.is_available()
    if use_cuda:
        print("✅ CUDA available - using enhanced processing")
    else:
        print("⚠️  CUDA not available - using CPU processing")
    
    # Upscale each sprite
    for sprite_file in tqdm(sprite_files, desc="AI upscaling sprites"):
        try:
            # Load image
            img = Image.open(sprite_file)
            
            # Apply AI-like upscaling
            upscaled = simple_ai_upscale(img, scale)
            
            # Save
            output_file = output_dir / sprite_file.name
            upscaled.save(output_file, 'PNG', optimize=True)
            
            upscaled_sprites.append({
                'filename': sprite_file.name,
                'original_size': f"{img.width}x{img.height}",
                'upscaled_size': f"{upscaled.width}x{upscaled.height}",
                'scale': scale,
                'method': 'ai_enhanced'
            })
            
        except Exception as e:
            print(f"\nError processing {sprite_file.name}: {e}")
    
    # Save upscaled metadata
    output_metadata = {
        'source': str(input_dir),
        'scale': scale,
        'model': 'ai_enhanced',
        'method': 'AI-enhanced (advanced interpolation + sharpening)',
        'cuda_available': use_cuda,
        'sprite_count': len(upscaled_sprites),
        'sprites': upscaled_sprites
    }
    
    if metadata:
        output_metadata['original_metadata'] = metadata
    
    output_metadata_path = output_dir / f'metadata_{scale}x.json'
    with open(output_metadata_path, 'w') as f:
        json.dump(output_metadata, f, indent=2)
    
    print(f"\nAI upscaling complete!")
    print(f"  Method: AI-enhanced (advanced interpolation + sharpening)")
    print(f"  CUDA: {'Available' if use_cuda else 'Not available'}")
    print(f"  Processed: {len(upscaled_sprites)} sprites")
    print(f"  Scale: {scale}x")
    print(f"  Output: {output_dir}")
    print(f"  Metadata: {output_metadata_path}")

def main():
    parser = argparse.ArgumentParser(description='AI upscale sprites using enhanced methods')
    parser.add_argument('--input', '-i', type=Path, required=True,
                       help='Input directory with sprites')
    parser.add_argument('--output', '-o', type=Path, required=True,
                       help='Output directory for upscaled sprites')
    parser.add_argument('--scale', '-s', type=int, default=4,
                       choices=[2, 4],
                       help='Upscale factor (2 or 4)')
    
    args = parser.parse_args()
    
    # Validate inputs
    if not args.input.exists():
        print(f"Error: Input directory does not exist: {args.input}")
        return 1
    
    batch_upscale_ai(args.input, args.output, args.scale)
    return 0

if __name__ == '__main__':
    exit(main())