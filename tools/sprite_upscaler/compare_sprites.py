#!/usr/bin/env python3
"""
compare_sprites.py - Generate side-by-side sprite comparisons
"""

import argparse
from pathlib import Path
from PIL import Image
import base64
from io import BytesIO

def create_comparison(original_dir: Path, upscaled_dir: Path, output_path: Path, max_sprites: int = 50):
    """Create HTML comparison of original vs upscaled sprites."""
    
    comparisons = []
    
    for original_path in sorted(original_dir.glob('*.png'))[:max_sprites]:
        upscaled_path = upscaled_dir / original_path.name
        if not upscaled_path.exists():
            continue
        
        # Load images
        original = Image.open(original_path)
        upscaled = Image.open(upscaled_path)
        
        # Convert to base64
        def to_b64(img):
            buffer = BytesIO()
            img.save(buffer, format='PNG')
            return base64.b64encode(buffer.getvalue()).decode('utf-8')
        
        comparisons.append({
            'name': original_path.stem,
            'original_b64': to_b64(original),
            'upscaled_b64': to_b64(upscaled),
            'original_size': f'{original.width}x{original.height}',
            'upscaled_size': f'{upscaled.width}x{upscaled.height}',
            'scale': upscaled.width // original.width if original.width > 0 else 0
        })
    
    # Generate HTML
    cards_html = ''
    for comp in comparisons:
        cards_html += f'''
        <div class="comparison-card">
            <h3>{comp['name']}</h3>
            <div class="images">
                <div class="image-container">
                    <span class="label">Original ({comp['original_size']})</span>
                    <img src="data:image/png;base64,{comp['original_b64']}" 
                         style="image-rendering: pixelated;">
                </div>
                <div class="image-container">
                    <span class="label">Upscaled {comp['scale']}x ({comp['upscaled_size']})</span>
                    <img src="data:image/png;base64,{comp['upscaled_b64']}">
                </div>
            </div>
        </div>
        '''
    
    html_content = f'''<!DOCTYPE html>
<html>
<head>
    <title>Sprite Comparison - Original vs Upscaled</title>
    <style>
        body {{
            font-family: 'Segoe UI', Arial, sans-serif;
            background: #1e1e1e;
            color: #d4d4d4;
            margin: 0;
            padding: 20px;
        }}
        h1 {{ color: #569cd6; }}
        .comparison-card {{
            background: #252526;
            border-radius: 8px;
            padding: 20px;
            margin: 20px 0;
        }}
        .comparison-card h3 {{
            color: #4ec9b0;
            margin-top: 0;
        }}
        .images {{
            display: flex;
            gap: 40px;
            align-items: flex-start;
        }}
        .image-container {{
            text-align: center;
        }}
        .label {{
            display: block;
            margin-bottom: 10px;
            color: #9cdcfe;
            font-size: 12px;
        }}
        .image-container img {{
            background: repeating-conic-gradient(#2d2d2d 0% 25%, #1e1e1e 0% 50%) 50% / 10px 10px;
            border: 1px solid #3c3c3c;
        }}
    </style>
</head>
<body>
    <h1>Sprite Comparison</h1>
    <p>Comparing {len(comparisons)} sprites from original vs upscaled</p>
    {cards_html}
</body>
</html>'''
    
    with open(output_path, 'w', encoding='utf-8') as f:
        f.write(html_content)
    
    print(f"Comparison generated: {output_path}")

def main():
    parser = argparse.ArgumentParser(description='Generate sprite comparison')
    parser.add_argument('--original', '-o', type=Path, required=True)
    parser.add_argument('--upscaled', '-u', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=Path('comparison.html'))
    parser.add_argument('--max', type=int, default=50, help='Max sprites to compare')
    args = parser.parse_args()
    
    create_comparison(args.original, args.upscaled, args.output, args.max)

if __name__ == '__main__':
    main()