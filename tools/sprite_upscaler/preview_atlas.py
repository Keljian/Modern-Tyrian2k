#!/usr/bin/env python3
"""
preview_atlas.py - Generate interactive HTML preview of sprite atlas
"""

import argparse
import json
from pathlib import Path
from PIL import Image
import base64
from io import BytesIO

def generate_preview(atlas_path: Path, metadata_path: Path, output_path: Path):
    """Generate interactive HTML preview of the sprite atlas."""
    
    # Load atlas image
    atlas = Image.open(atlas_path)
    
    # Convert to base64 for embedding
    buffer = BytesIO()
    atlas.save(buffer, format='PNG')
    atlas_b64 = base64.b64encode(buffer.getvalue()).decode('utf-8')
    
    # Load metadata
    with open(metadata_path, 'r') as f:
        metadata = json.load(f)
    
    # Generate sprite rectangles as SVG
    svg_rects = []
    for sprite_name, sprite_data in metadata.get('sprites', {}).items():
        x = sprite_data['x']
        y = sprite_data['y']
        w = sprite_data['width']
        h = sprite_data['height']
        svg_rects.append(f'''
            <rect x="{x}" y="{y}" width="{w}" height="{h}" 
                  class="sprite-rect" 
                  data-name="{sprite_name}"
                  data-original-w="{sprite_data.get('original_width', w)}"
                  data-original-h="{sprite_data.get('original_height', h)}"/>
        ''')
    
    html_content = f'''<!DOCTYPE html>
<html>
<head>
    <title>Sprite Atlas Preview - {atlas_path.name}</title>
    <style>
        body {{
            font-family: 'Segoe UI', Arial, sans-serif;
            background: #1e1e1e;
            color: #d4d4d4;
            margin: 0;
            padding: 20px;
        }}
        h1 {{ color: #569cd6; }}
        .container {{
            display: flex;
            gap: 20px;
        }}
        .atlas-container {{
            position: relative;
            border: 2px solid #3c3c3c;
            background: repeating-conic-gradient(#2d2d2d 0% 25%, #1e1e1e 0% 50%) 50% / 20px 20px;
        }}
        .atlas-container img {{
            display: block;
            max-width: 100%;
        }}
        .atlas-container svg {{
            position: absolute;
            top: 0;
            left: 0;
            width: 100%;
            height: 100%;
            pointer-events: none;
        }}
        .sprite-rect {{
            fill: transparent;
            stroke: rgba(86, 156, 214, 0.5);
            stroke-width: 1;
            pointer-events: all;
            cursor: pointer;
        }}
        .sprite-rect:hover {{
            stroke: #4ec9b0;
            stroke-width: 2;
            fill: rgba(78, 201, 176, 0.1);
        }}
        .sprite-rect.selected {{
            stroke: #ce9178;
            stroke-width: 2;
            fill: rgba(206, 145, 120, 0.2);
        }}
        .info-panel {{
            min-width: 300px;
            background: #252526;
            padding: 20px;
            border-radius: 4px;
        }}
        .info-panel h2 {{ color: #4ec9b0; margin-top: 0; }}
        .info-item {{ margin: 10px 0; }}
        .info-label {{ color: #9cdcfe; }}
        .info-value {{ color: #ce9178; font-family: monospace; }}
        .stats {{ margin-top: 20px; padding-top: 20px; border-top: 1px solid #3c3c3c; }}
        #search {{
            width: 100%;
            padding: 8px;
            margin-bottom: 10px;
            background: #3c3c3c;
            border: 1px solid #4c4c4c;
            color: #d4d4d4;
            border-radius: 4px;
        }}
    </style>
</head>
<body>
    <h1>Sprite Atlas Preview</h1>
    <p>Atlas: <code>{atlas_path.name}</code> | 
       Size: {atlas.width}x{atlas.height} | 
       Sprites: {len(metadata.get('sprites', {}))}</p>
    
    <div class="container">
        <div class="atlas-container">
            <img src="data:image/png;base64,{atlas_b64}" alt="Sprite Atlas">
            <svg viewBox="0 0 {atlas.width} {atlas.height}" preserveAspectRatio="none">
                {''.join(svg_rects)}
            </svg>
        </div>
        
        <div class="info-panel">
            <h2>Sprite Info</h2>
            <input type="text" id="search" placeholder="Search sprites...">
            <div id="sprite-info">
                <p>Hover over a sprite to see details</p>
            </div>
            <div class="stats">
                <h3>Atlas Statistics</h3>
                <div class="info-item">
                    <span class="info-label">Total Sprites:</span>
                    <span class="info-value">{len(metadata.get('sprites', {}))}</span>
                </div>
                <div class="info-item">
                    <span class="info-label">Atlas Size:</span>
                    <span class="info-value">{atlas.width} x {atlas.height}</span>
                </div>
                <div class="info-item">
                    <span class="info-label">Scale Factor:</span>
                    <span class="info-value">{metadata.get('scale', 'N/A')}x</span>
                </div>
            </div>
        </div>
    </div>
    
    <script>
        const rects = document.querySelectorAll('.sprite-rect');
        const infoDiv = document.getElementById('sprite-info');
        const searchInput = document.getElementById('search');
        
        rects.forEach(rect => {{
            rect.addEventListener('mouseenter', () => {{
                const name = rect.dataset.name;
                const x = rect.getAttribute('x');
                const y = rect.getAttribute('y');
                const w = rect.getAttribute('width');
                const h = rect.getAttribute('height');
                const origW = rect.dataset.originalW;
                const origH = rect.dataset.originalH;
                
                infoDiv.innerHTML = `
                    <div class="info-item">
                        <span class="info-label">Name:</span>
                        <span class="info-value">${{name}}</span>
                    </div>
                    <div class="info-item">
                        <span class="info-label">Position:</span>
                        <span class="info-value">${{x}}, ${{y}}</span>
                    </div>
                    <div class="info-item">
                        <span class="info-label">Size:</span>
                        <span class="info-value">${{w}} x ${{h}}</span>
                    </div>
                    <div class="info-item">
                        <span class="info-label">Original:</span>
                        <span class="info-value">${{origW}} x ${{origH}}</span>
                    </div>
                `;
            }});
            
            rect.addEventListener('click', () => {{
                rects.forEach(r => r.classList.remove('selected'));
                rect.classList.add('selected');
            }});
        }});
        
        searchInput.addEventListener('input', (e) => {{
            const query = e.target.value.toLowerCase();
            rects.forEach(rect => {{
                const name = rect.dataset.name.toLowerCase();
                rect.style.opacity = name.includes(query) ? '1' : '0.2';
            }});
        }});
    </script>
</body>
</html>'''

    with open(output_path, 'w', encoding='utf-8') as f:
        f.write(html_content)
    
    print(f"Preview generated: {output_path}")

def main():
    parser = argparse.ArgumentParser(description='Generate sprite atlas preview')
    parser.add_argument('atlas', type=Path, help='Path to atlas PNG')
    parser.add_argument('--metadata', '-m', type=Path, help='Path to metadata JSON')
    parser.add_argument('--output', '-o', type=Path, default=Path('preview.html'))
    args = parser.parse_args()
    
    if args.metadata is None:
        args.metadata = args.atlas.with_suffix('.json')
    
    generate_preview(args.atlas, args.metadata, args.output)

if __name__ == '__main__':
    main()