#!/usr/bin/env python3
"""
upscale_ai_enhanced.py - True AI-powered sprite upscaling with CUDA acceleration

Features:
- Real-ESRGAN for high-quality AI upscaling
- CUDA acceleration (falls back to CPU)
- Smart edge detection and smoothing
- Gradient blending for smooth transitions
- Multiple quality modes (pixel-art preservation vs smooth AI)
- Intelligent alpha channel handling
"""

import argparse
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter
import torch
import cv2
from tqdm import tqdm
import json
import warnings
warnings.filterwarnings('ignore')

# Try importing Real-ESRGAN
try:
    from basicsr.archs.rrdbnet_arch import RRDBNet
    from realesrgan import RealESRGANer
    from realesrgan.archs.srvgg_arch import SRVGGNetCompact
    REALESRGAN_AVAILABLE = True
except ImportError:
    REALESRGAN_AVAILABLE = False
    print("Warning: Real-ESRGAN not available, will use fallback methods")


class AIUpscaler:
    """AI-powered sprite upscaler with multiple quality modes."""

    def __init__(self, scale: int = 2, mode: str = 'smooth', use_cuda: bool = True):
        """
        Initialize AI upscaler.

        Args:
            scale: Upscaling factor (2 or 4)
            mode: Quality mode ('smooth', 'balanced', 'pixel-art')
            use_cuda: Use CUDA if available
        """
        self.scale = scale
        self.mode = mode
        self.device = 'cuda' if use_cuda and torch.cuda.is_available() else 'cpu'
        self.upsampler = None

        print(f"[AIUpscaler] Initializing...")
        print(f"  Scale: {scale}x")
        print(f"  Mode: {mode}")
        print(f"  Device: {self.device}")
        print(f"  CUDA available: {torch.cuda.is_available()}")

        if torch.cuda.is_available():
            print(f"  GPU: {torch.cuda.get_device_name(0)}")
            print(f"  VRAM: {torch.cuda.get_device_properties(0).total_memory / 1024**3:.1f} GB")

        self._initialize_model()

    def _initialize_model(self):
        """Initialize Real-ESRGAN model."""
        if not REALESRGAN_AVAILABLE:
            print("[AIUpscaler] Real-ESRGAN not available, using fallback")
            return

        try:
            # Determine model based on scale and mode
            if self.scale == 4:
                if self.mode == 'smooth':
                    # RealESRGAN_x4plus for smooth, detailed upscaling
                    model = RRDBNet(num_in_ch=3, num_out_ch=3, num_feat=64,
                                   num_block=23, num_grow_ch=32, scale=4)
                    model_path = 'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.1.0/RealESRGAN_x4plus.pth'
                    model_name = 'RealESRGAN_x4plus'
                else:
                    # RealESRGAN_x4plus_anime for pixel art (less aggressive smoothing)
                    model = RRDBNet(num_in_ch=3, num_out_ch=3, num_feat=64,
                                   num_block=23, num_grow_ch=32, scale=4)
                    model_path = 'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.2.4/RealESRGAN_x4plus_anime_6B.pth'
                    model_name = 'RealESRGAN_x4plus_anime_6B'
            else:  # scale == 2
                # Use lighter model for 2x
                model = SRVGGNetCompact(num_in_ch=3, num_out_ch=3, num_feat=64,
                                       num_conv=32, upscale=2, act_type='prelu')
                model_path = 'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/realesr-general-x4v3.pth'
                model_name = 'realesr-general-wdn-x4v3'

            # Initialize upsampler
            self.upsampler = RealESRGANer(
                scale=self.scale,
                model_path=model_path,
                model=model,
                tile=192,  # Tile size for VRAM management (sprites are small)
                tile_pad=10,
                pre_pad=0,
                half=True if self.device == 'cuda' else False,  # FP16 for CUDA
                device=self.device
            )

            print(f"[AIUpscaler] Loaded model: {model_name}")
            print(f"[AIUpscaler] Ready for AI upscaling with CUDA: {self.device == 'cuda'}")

        except Exception as e:
            print(f"[AIUpscaler] Failed to load Real-ESRGAN: {e}")
            print(f"[AIUpscaler] Will use fallback methods")
            self.upsampler = None

    def upscale_sprite(self, img: Image.Image) -> Image.Image:
        """
        Upscale a single sprite with AI.

        Args:
            img: Input PIL Image (RGBA)

        Returns:
            Upscaled PIL Image (RGBA)
        """
        # Handle alpha channel separately
        has_alpha = img.mode == 'RGBA'
        if has_alpha:
            # Split alpha and RGB
            rgb_img = img.convert('RGB')
            alpha = np.array(img.split()[-1])
        else:
            rgb_img = img.convert('RGB')
            alpha = None

        # Convert to numpy for AI processing
        img_np = np.array(rgb_img)

        # Try AI upscaling
        if self.upsampler is not None:
            try:
                output_np = self._ai_upscale(img_np)
            except Exception as e:
                print(f"[AIUpscaler] AI upscaling failed: {e}, using fallback")
                output_np = self._fallback_upscale(img_np)
        else:
            output_np = self._fallback_upscale(img_np)

        # Apply post-processing based on mode
        if self.mode == 'smooth':
            output_np = self._apply_smoothing(output_np, strength=0.7)
        elif self.mode == 'balanced':
            output_np = self._apply_smoothing(output_np, strength=0.3)
        # pixel-art mode: no additional smoothing

        # Handle alpha channel
        if has_alpha:
            # Upscale alpha with edge-aware filtering
            alpha_upscaled = self._upscale_alpha(alpha, self.scale)

            # Combine RGB and alpha
            output_img = Image.fromarray(output_np, mode='RGB')
            output_img.putalpha(Image.fromarray(alpha_upscaled, mode='L'))
        else:
            output_img = Image.fromarray(output_np, mode='RGB')

        return output_img

    def _ai_upscale(self, img_np: np.ndarray) -> np.ndarray:
        """Upscale using Real-ESRGAN."""
        # Real-ESRGAN expects BGR format
        img_bgr = cv2.cvtColor(img_np, cv2.COLOR_RGB2BGR)

        # Upscale with Real-ESRGAN
        output_bgr, _ = self.upsampler.enhance(img_bgr, outscale=self.scale)

        # Convert back to RGB
        output_rgb = cv2.cvtColor(output_bgr, cv2.COLOR_BGR2RGB)

        return output_rgb

    def _fallback_upscale(self, img_np: np.ndarray) -> np.ndarray:
        """Fallback upscaling using enhanced bicubic + neural-style smoothing."""
        h, w = img_np.shape[:2]
        new_h, new_w = h * self.scale, w * self.scale

        # Use PIL for high-quality interpolation
        img_pil = Image.fromarray(img_np, mode='RGB')

        if self.mode == 'smooth':
            # Bicubic for smooth results
            upscaled = img_pil.resize((new_w, new_h), Image.BICUBIC)
            # Apply bilateral filter for edge-preserving smoothing
            upscaled_np = np.array(upscaled)
            upscaled_np = cv2.bilateralFilter(upscaled_np, 9, 75, 75)
        elif self.mode == 'balanced':
            # Lanczos for balance
            upscaled = img_pil.resize((new_w, new_h), Image.LANCZOS)
            upscaled_np = np.array(upscaled)
            # Light sharpening
            kernel = np.array([[-0.5, -0.5, -0.5],
                              [-0.5,  5.0, -0.5],
                              [-0.5, -0.5, -0.5]])
            upscaled_np = cv2.filter2D(upscaled_np, -1, kernel * 0.2)
            upscaled_np = np.clip(upscaled_np, 0, 255).astype(np.uint8)
        else:  # pixel-art
            # Nearest neighbor for pixel art
            upscaled = img_pil.resize((new_w, new_h), Image.NEAREST)
            upscaled_np = np.array(upscaled)

        return upscaled_np

    def _apply_smoothing(self, img_np: np.ndarray, strength: float = 0.5) -> np.ndarray:
        """
        Apply edge-aware smoothing with gradient blending.

        Args:
            img_np: Input image (RGB)
            strength: Smoothing strength (0.0-1.0)

        Returns:
            Smoothed image
        """
        if strength < 0.01:
            return img_np

        # Detect edges using Canny
        gray = cv2.cvtColor(img_np, cv2.COLOR_RGB2GRAY)
        edges = cv2.Canny(gray, 50, 150)

        # Create edge mask (dilated slightly)
        kernel = np.ones((3, 3), np.uint8)
        edge_mask = cv2.dilate(edges, kernel, iterations=1) / 255.0

        # Apply bilateral filter (edge-preserving smoothing)
        d = int(9 * strength)
        sigma_color = int(75 * strength)
        sigma_space = int(75 * strength)
        smoothed = cv2.bilateralFilter(img_np, d, sigma_color, sigma_space)

        # Blend: preserve edges, smooth flat areas
        # Edge areas: less smoothing (more original)
        # Flat areas: more smoothing (more filtered)
        edge_mask_3ch = np.stack([edge_mask] * 3, axis=-1)
        blended = (img_np * edge_mask_3ch +
                  smoothed * (1 - edge_mask_3ch) * strength +
                  img_np * (1 - strength))

        return np.clip(blended, 0, 255).astype(np.uint8)

    def _upscale_alpha(self, alpha: np.ndarray, scale: int) -> np.ndarray:
        """
        Upscale alpha channel with edge preservation.

        For transparency, we want sharp edges but smooth gradients.
        """
        h, w = alpha.shape
        new_h, new_w = h * scale, w * scale

        # Detect if alpha has gradients (semi-transparency)
        unique_values = np.unique(alpha)
        has_gradients = len(unique_values) > 2

        if has_gradients:
            # Use bicubic for smooth gradients
            alpha_pil = Image.fromarray(alpha, mode='L')
            alpha_upscaled = alpha_pil.resize((new_w, new_h), Image.BICUBIC)
            alpha_np = np.array(alpha_upscaled)
        else:
            # Use nearest neighbor for hard edges (binary transparency)
            alpha_pil = Image.fromarray(alpha, mode='L')
            alpha_upscaled = alpha_pil.resize((new_w, new_h), Image.NEAREST)
            alpha_np = np.array(alpha_upscaled)

        return alpha_np


def upscale_directory(input_dir: Path, output_dir: Path, scale: int = 2,
                     mode: str = 'smooth', use_cuda: bool = True):
    """
    Upscale all sprites in a directory.

    Args:
        input_dir: Directory containing original sprites
        output_dir: Output directory for upscaled sprites
        scale: Upscaling factor (2 or 4)
        mode: Quality mode ('smooth', 'balanced', 'pixel-art')
        use_cuda: Use CUDA if available
    """
    # Create output directory
    output_dir.mkdir(parents=True, exist_ok=True)

    # Find all PNG files
    sprite_files = sorted(input_dir.glob('*.png'))
    if not sprite_files:
        print(f"No PNG files found in {input_dir}")
        return

    print(f"\n[Upscaling] Found {len(sprite_files)} sprites")
    print(f"[Upscaling] Mode: {mode}, Scale: {scale}x")

    # Initialize upscaler
    upscaler = AIUpscaler(scale=scale, mode=mode, use_cuda=use_cuda)

    # Statistics
    stats = {
        'total': len(sprite_files),
        'success': 0,
        'failed': 0,
        'mode': mode,
        'scale': scale
    }

    # Process each sprite
    for sprite_path in tqdm(sprite_files, desc="Upscaling sprites"):
        try:
            # Load sprite
            sprite = Image.open(sprite_path)

            # Upscale
            upscaled = upscaler.upscale_sprite(sprite)

            # Save
            output_path = output_dir / sprite_path.name
            upscaled.save(output_path, 'PNG', optimize=True)

            stats['success'] += 1

        except Exception as e:
            print(f"\n[Error] Failed to upscale {sprite_path.name}: {e}")
            stats['failed'] += 1

    # Save metadata
    metadata = {
        'input_dir': str(input_dir),
        'output_dir': str(output_dir),
        'scale': scale,
        'mode': mode,
        'cuda_used': upscaler.device == 'cuda',
        'statistics': stats
    }

    metadata_path = output_dir / 'upscale_metadata.json'
    with open(metadata_path, 'w') as f:
        json.dump(metadata, f, indent=2)

    print(f"\n[Complete] Upscaling finished:")
    print(f"  Success: {stats['success']}/{stats['total']}")
    print(f"  Failed: {stats['failed']}")
    print(f"  Output: {output_dir}")
    print(f"  Metadata: {metadata_path}")


def main():
    parser = argparse.ArgumentParser(
        description='AI-powered sprite upscaling with Real-ESRGAN and CUDA',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Quality Modes:
  smooth     - Maximum smoothing, gradient blending (best for artwork)
  balanced   - Moderate smoothing, preserves some pixel art feel
  pixel-art  - Minimal smoothing, preserves sharp pixel edges

Examples:
  # Smooth 4x upscaling with CUDA
  python upscale_ai_enhanced.py -i sprites/ -o upscaled_4x/ -s 4 -m smooth

  # Pixel-art preserving 2x upscaling
  python upscale_ai_enhanced.py -i sprites/ -o upscaled_2x/ -s 2 -m pixel-art

  # CPU-only upscaling
  python upscale_ai_enhanced.py -i sprites/ -o upscaled/ --no-cuda
        """
    )

    parser.add_argument('-i', '--input', type=Path, required=True,
                       help='Input directory with sprites')
    parser.add_argument('-o', '--output', type=Path, required=True,
                       help='Output directory for upscaled sprites')
    parser.add_argument('-s', '--scale', type=int, default=2, choices=[2, 4],
                       help='Upscaling factor (default: 2)')
    parser.add_argument('-m', '--mode', type=str, default='smooth',
                       choices=['smooth', 'balanced', 'pixel-art'],
                       help='Quality mode (default: smooth)')
    parser.add_argument('--no-cuda', action='store_true',
                       help='Disable CUDA, use CPU only')

    args = parser.parse_args()

    # Validate input
    if not args.input.exists():
        print(f"Error: Input directory does not exist: {args.input}")
        return 1

    # Run upscaling
    upscale_directory(
        input_dir=args.input,
        output_dir=args.output,
        scale=args.scale,
        mode=args.mode,
        use_cuda=not args.no_cuda
    )

    return 0


if __name__ == '__main__':
    exit(main())
