#!/usr/bin/env python3
"""
Converts Sonic Advance 1 sprites, palette, Ring sprite, and HUD tiles from
SAT-R/sa2 into Mega Man Zero 3 (rmz3) native assembly format (src/sonic/sonic_sprites.s).
"""
import glob
import os
import sys
from PIL import Image

SA2_REF = "/home/antigravity/sa2-ref"
TILES_DIR = os.path.join(SA2_REF, "graphics/sa1/obj_tiles/4bpp")
PAL_PATH = os.path.join(SA2_REF, "graphics/sa1/obj_palettes/pal_000.pal")
OUT_PATH = "/home/antigravity/anon-uk/smmz3/src/sonic/sonic_sprites.s"

# rmz3 SUPRITE_SIZE index table (must match tools/dev/metasprite.ts)
OAM_SIZES = [
    (8, 8), (16, 16), (32, 32), (64, 64),
    (16, 8), (32, 8), (32, 16), (64, 32),
    (8, 16), (8, 32), (16, 32), (32, 64),
]

def rgb_to_rgb555(r, g, b):
    return ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)

def load_jasc_pal(path):
    with open(path) as f:
        lines = [l.strip() for l in f.readlines() if l.strip()]
    colors = []
    for l in lines[3:19]:
        r, g, b = map(int, l.split())
        colors.append((r, g, b))
    return colors

def img_to_4bpp_tiles(im, x0, y0, w, h):
    """Extract w x h region (multiples of 8) into GBA 4bpp tile bytes."""
    px = im.load()
    iw, ih = im.size
    out = bytearray()
    for ty in range(0, h, 8):
        for tx in range(0, w, 8):
            for py in range(8):
                for px_i in range(0, 8, 2):
                    sx0 = x0 + tx + px_i
                    sy0 = y0 + ty + py
                    sx1 = sx0 + 1
                    c0 = px[sx0, sy0] & 0xF if (0 <= sx0 < iw and 0 <= sy0 < ih) else 0
                    c1 = px[sx1, sy0] & 0xF if (0 <= sx1 < iw and 0 <= sy0 < ih) else 0
                    out.append(c0 | (c1 << 4))
    return bytes(out)

def choose_oam_layout(bw, bh):
    """Choose a compact list of (ox, oy, sw, sh) covering (bw, bh) within <= 24 tiles."""
    if bw <= 16 and bh <= 16:
        return [(0, 0, 16, 16)]
    if bw <= 32 and bh <= 16:
        return [(0, 0, 32, 16)]
    if bw <= 16 and bh <= 32:
        return [(0, 0, 16, 32)]
    if bw <= 32 and bh <= 32:
        return [(0, 0, 32, 32)]
    if bw <= 32 and bh <= 40:
        return [(0, 0, 32, 32), (0, 32, 32, 8)]
    if bw <= 32 and bh <= 48:
        return [(0, 0, 32, 32), (0, 32, 32, 16)]
    if bw <= 48 and bh <= 32:
        return [(0, 0, 32, 32), (32, 0, 16, 32)]
    # Fallback: clamp to 32x32 centered
    return [(0, 0, 32, 32)]

def convert_animation(name, anim_id, max_frames, durations, loop=True, center_y=False):
    files = sorted(glob.glob(os.path.join(TILES_DIR, f"a{anim_id:04d}_f*.png")))
    if not files:
        raise RuntimeError(f"No frames found for anim {anim_id}")
    files = files[:max_frames]

    sheets_bytes = []
    metasprites = []  # list of (sheet_idx, [(attr, x_s8, y_s8), ...])

    for fidx, fpath in enumerate(files):
        im = Image.open(fpath)
        px = im.load()
        iw, ih = im.size
        min_x, min_y, max_x, max_y = iw, ih, -1, -1
        for y in range(ih):
            for x in range(iw):
                if (px[x, y] & 0xF) != 0:
                    if x < min_x: min_x = x
                    if y < min_y: min_y = y
                    if x > max_x: max_x = x
                    if y > max_y: max_y = y
        if max_x < min_x:
            min_x, min_y, max_x, max_y = 0, 0, 15, 15

        bw = max_x - min_x + 1
        bh = max_y - min_y + 1
        layout = choose_oam_layout(bw, bh)
        total_w = max(ox + sw for ox, oy, sw, sh in layout)
        total_h = max(oy + sh for ox, oy, sw, sh in layout)

        # Center crop box around bounding box
        crop_x0 = min_x - (total_w - bw) // 2
        if center_y:
            crop_y0 = min_y - (total_h - bh) // 2
        else:
            # Align bottom of Sonic's feet (max_y + 1) to bottom of total_h
            crop_y0 = (max_y + 1) - total_h

        # OAM position relative to entity origin (MMZ3 player feet baseline is y = +4)
        base_oam_x = -total_w // 2
        if center_y:
            base_oam_y = -total_h // 2 - 10
        else:
            base_oam_y = -total_h + 4

        sheet_data = bytearray()
        subsprites = []
        tile_cursor = 0
        for ox, oy, sw, sh in layout:
            tiles = img_to_4bpp_tiles(im, crop_x0 + ox, crop_y0 + oy, sw, sh)
            sheet_data.extend(tiles)
            size_idx = OAM_SIZES.index((sw, sh))
            attr = (size_idx << 12) | (tile_cursor & 0x3FF)
            sx = base_oam_x + ox
            sy = base_oam_y + oy
            subsprites.append((attr, sx & 0xFF, sy & 0xFF))
            tile_cursor += (sw // 8) * (sh // 8)

        sheets_bytes.append(bytes(sheet_data))
        metasprites.append((fidx, subsprites))

    # Build assembly
    lines = []
    lines.append(f"\n@ ==========================================")
    lines.append(f"@ Sonic Animation: {name} (SA1 a{anim_id:04d}, {len(files)} frames)")
    lines.append(f"@ ==========================================")

    # Graphic headers
    lines.append(".balign 4, 0")
    lines.append(f".global gSonicGraphicHeader_{name}")
    lines.append(f"gSonicGraphicHeader_{name}:")
    for i, sb in enumerate(sheets_bytes):
        nbytes = len(sb)
        rowsize = nbytes // 4
        lines.append(f"\t.4byte gSonicSheet_{name}_{i}-.")
        lines.append(f"\t.4byte {nbytes} | (0 << 22)")
        lines.append(f"\t.2byte {rowsize}, 0 @ BPP4")
    for i, sb in enumerate(sheets_bytes):
        lines.append(".balign 4, 0")
        lines.append(f"gSonicSheet_{name}_{i}:")
        for off in range(0, len(sb), 16):
            chunk = sb[off:off+16]
            lines.append("\t.byte " + ",".join(f"0x{b:02x}" for b in chunk))

    # Metasprite
    lines.append(".balign 4, 0")
    lines.append(f".global gSonicMetaSprite_{name}")
    lines.append(f"gSonicMetaSprite_{name}:")
    num_frames = len(metasprites)
    # Header table: 4 bytes per frame
    sub_sizes = [len(subs) * 4 for _, subs in metasprites]
    for i, (sheet_idx, subs) in enumerate(metasprites):
        ofs = 4 * num_frames + sum(sub_sizes[:i])
        lines.append(f"\t.2byte {ofs}")
        lines.append(f"\t.byte {len(subs)}, {sheet_idx}")
    for _, subs in metasprites:
        for attr, sx, sy in subs:
            lines.append(f"\t.2byte 0x{attr:04x}")
            lines.append(f"\t.byte {sx}, {sy}")

    # Animation sequence
    lines.append(".balign 4, 0")
    lines.append(f".global gSonicAnimSeq_{name}")
    lines.append(f"gSonicAnimSeq_{name}:")
    lines.append("\t.4byte .+4")
    for i in range(num_frames):
        dur = durations[i] if i < len(durations) else durations[-1]
        lines.append(f"\t.byte {i}, {dur}")
    if loop:
        lines.append("\t.byte 0, 254 @ AC_GOTO 0")
    else:
        lines.append("\t.byte 0, 255 @ AC_TERMINATOR")
    lines.append(".balign 4, 0")
    return "\n".join(lines)


# Crisp 8x8 bitmap font for SA1 HUD (digits, letters, punctuation)
# Palette indices for HUD (BG palette 15):
#   0: transparent
#   1: dark outline / shadow (black #101018)
#   2: white (#F8F8F8)
#   3: light gray shadow (#B8C0D0)
#   4: bright gold/yellow (#F8D800)
#   5: deep orange/gold (#E88800)
#   6: bright red (#F82820)
#   7: dark red (#A80808)
#   8: sonic blue (#0040E8)
#   9: sonic dark blue (#002098)
#  10: sonic light blue (#0098F8)
#  11: sonic peach (#F8A850)
#  12: sonic brown (#985010)
#  13: green (#00B828)
#  14: pale yellow (#F8F898)
#  15: gray (#707078)

HUD_PALETTE_RGB = [
    (0, 0, 0),        # 0 transparent
    (16, 16, 24),     # 1 outline black
    (248, 248, 248),  # 2 white
    (184, 192, 208),  # 3 silver/gray
    (248, 216, 0),    # 4 yellow/gold
    (232, 136, 0),    # 5 orange/gold
    (248, 32, 32),    # 6 bright red
    (168, 8, 8),      # 7 dark red
    (0, 64, 238),     # 8 sonic blue
    (0, 32, 156),     # 9 sonic dark blue
    (0, 156, 248),    # 10 sonic cyan/highlight
    (248, 172, 82),   # 11 peach
    (156, 82, 16),    # 12 brown
    (0, 184, 40),     # 13 green
    (248, 248, 156),  # 14 pale yellow
    (115, 115, 115),  # 15 dark gray
]

FONT_5X6 = {
    '0': ["01110", "10011", "10101", "11001", "10001", "01110"],
    '1': ["00100", "01100", "00100", "00100", "00100", "01110"],
    '2': ["01110", "10001", "00010", "00100", "01000", "11111"],
    '3': ["11110", "00001", "01110", "00001", "00001", "11110"],
    '4': ["00010", "00110", "01010", "11111", "00010", "00010"],
    '5': ["11111", "10000", "11110", "00001", "10001", "01110"],
    '6': ["01110", "10000", "11110", "10001", "10001", "01110"],
    '7': ["11111", "00001", "00010", "00100", "01000", "01000"],
    '8': ["01110", "10001", "01110", "10001", "10001", "01110"],
    '9': ["01110", "10001", "01111", "00001", "10001", "01110"],
    ':': ["00000", "00100", "00000", "00000", "00100", "00000"],
    '.': ["00000", "00000", "00000", "00000", "00100", "00100"],
    'x': ["00000", "10001", "01010", "00100", "01010", "10001"],
    'S': ["01111", "10000", "01110", "00001", "00001", "11110"],
    'C': ["01110", "10001", "10000", "10000", "10001", "01110"],
    'O': ["01110", "10001", "10001", "10001", "10001", "01110"],
    'R': ["11110", "10001", "11110", "10100", "10010", "10001"],
    'E': ["11111", "10000", "11110", "10000", "10000", "11111"],
    'T': ["11111", "00100", "00100", "00100", "00100", "00100"],
    'I': ["01110", "00100", "00100", "00100", "00100", "01110"],
    'M': ["10001", "11011", "10101", "10001", "10001", "10001"],
    'N': ["10001", "11001", "10101", "10011", "10001", "10001"],
    'G': ["01110", "10000", "10011", "10001", "10001", "01110"],
}

def render_glyph_tile(ch, col_top, col_bot):
    """Render a 5x6 glyph into an 8x8 4bpp tile with 1px black outline."""
    grid = [[0]*8 for _ in range(8)]
    pat = FONT_5X6[ch]
    # Draw glyph at (1, 1)
    for y in range(6):
        for x in range(5):
            if pat[y][x] == '1':
                grid[y + 1][x + 1] = col_top if y < 3 else col_bot
    # Add 1px black outline around non-zero pixels
    out = [row[:] for row in grid]
    for y in range(8):
        for x in range(8):
            if grid[y][x] == 0:
                for dy, dx in [(-1,0),(1,0),(0,-1),(0,1),(1,1)]:
                    ny, nx = y + dy, x + dx
                    if 0 <= ny < 8 and 0 <= nx < 8 and grid[ny][nx] != 0:
                        out[y][x] = 1
                        break
    # Encode 4bpp
    b = bytearray()
    for y in range(8):
        for x in range(0, 8, 2):
            b.append((out[y][x] & 0xF) | ((out[y][x+1] & 0xF) << 4))
    return bytes(b)

def map_pal_color_to_hud(r, g, b):
    best_i = 1
    best_d = 10**9
    for i in range(1, 16):
        pr, pg, pb = HUD_PALETTE_RGB[i]
        d = (r - pr)**2 + (g - pg)**2 + (b - pb)**2
        if d < best_d:
            best_d = d
            best_i = i
    return best_i

def extract_sa1_icon_2x2(png_path, pal_rgb):
    """Extract a 16x16 icon (4 tiles) from an SA1 4bpp PNG and remap to HUD palette."""
    im = Image.open(png_path)
    px = im.load()
    iw, ih = im.size
    # Find bounding box
    min_x, min_y, max_x, max_y = iw, ih, -1, -1
    for y in range(ih):
        for x in range(iw):
            if (px[x, y] & 0xF) != 0:
                min_x = min(min_x, x); min_y = min(min_y, y)
                max_x = max(max_x, x); max_y = max(max_y, y)
    # Build 16x16 grid centered on bbox (downscale if > 16)
    bw = max_x - min_x + 1
    bh = max_y - min_y + 1
    grid = [[0]*16 for _ in range(16)]
    for y in range(16):
        for x in range(16):
            if bw <= 16 and bh <= 16:
                sx = min_x + x - (16 - bw)//2
                sy = min_y + y - (16 - bh)//2
            else:
                sx = min_x + (x * bw) // 16
                sy = min_y + (y * bh) // 16
            if 0 <= sx < iw and 0 <= sy < ih:
                idx = px[sx, sy] & 0xF
                if idx != 0:
                    r, g, b = pal_rgb[idx]
                    grid[y][x] = map_pal_color_to_hud(r, g, b)
    # Emit 4 tiles (TL, TR, BL, BR)
    tiles = bytearray()
    for ty in (0, 8):
        for tx in (0, 8):
            for py in range(8):
                for px_i in range(0, 8, 2):
                    c0 = grid[ty + py][tx + px_i]
                    c1 = grid[ty + py][tx + px_i + 1]
                    tiles.append((c0 & 0xF) | ((c1 & 0xF) << 4))
    return bytes(tiles)

def build_hud_section(sa1_pal_rgb):
    tiles = bytearray()
    # 0..9: white digits
    for d in "0123456789":
        tiles.extend(render_glyph_tile(d, 2, 3))
    # 10..19: red digits (for 0 RINGS flash)
    for d in "0123456789":
        tiles.extend(render_glyph_tile(d, 6, 7))
    # 20: ':', 21: '.', 22: 'x'
    tiles.extend(render_glyph_tile(':', 4, 5))
    tiles.extend(render_glyph_tile('.', 4, 5))
    tiles.extend(render_glyph_tile('x', 4, 5))
    # 23..27: SCORE (yellow/gold)
    for ch in "SCORE":
        tiles.extend(render_glyph_tile(ch, 4, 5))
    # 28..31: TIME (yellow/gold)
    for ch in "TIME":
        tiles.extend(render_glyph_tile(ch, 4, 5))
    # 32..36: RINGS (yellow/gold)
    for ch in "RINGS":
        tiles.extend(render_glyph_tile(ch, 4, 5))
    # 37..41: RINGS (red warning flash)
    for ch in "RINGS":
        tiles.extend(render_glyph_tile(ch, 6, 7))
    # 42..45: Sonic life icon (2x2 tiles cropped from Sonic's head in SA1 a0000_f000.png)
    sonic_head_path = os.path.join(TILES_DIR, "a0000_f000.png")
    if os.path.exists(sonic_head_path):
        im = Image.open(sonic_head_path)
        px = im.load()
        iw, ih = im.size
        min_x, min_y, max_x, max_y = iw, ih, -1, -1
        for y in range(ih):
            for x in range(iw):
                if (px[x, y] & 0xF) != 0:
                    min_x = min(min_x, x); min_y = min(min_y, y)
                    max_x = max(max_x, x); max_y = max(max_y, y)
        # Crop Sonic's head (top 18px, flipped right-facing) into 16x16
        head_h = min(18, max_y - min_y + 1)
        head_w = min(20, max_x - min_x + 1)
        grid = [[0]*16 for _ in range(16)]
        for y in range(16):
            for x in range(16):
                # Flip horizontally so Sonic's face looks right!
                sx = min_x + ((15 - x) * head_w) // 16
                sy = min_y + (y * head_h) // 16
                if 0 <= sx < iw and 0 <= sy < ih:
                    idx = px[sx, sy] & 0xF
                    if idx != 0:
                        r, g, b = sa1_pal_rgb[idx]
                        grid[y][x] = map_pal_color_to_hud(r, g, b)
        for ty in (0, 8):
            for tx in (0, 8):
                for py in range(8):
                    for px_i in range(0, 8, 2):
                        c0 = grid[ty + py][tx + px_i]
                        c1 = grid[ty + py][tx + px_i + 1]
                        tiles.append((c0 & 0xF) | ((c1 & 0xF) << 4))
    else:
        tiles.extend(bytes(128))
    # 46..49: Tails life icon (2x2 tiles cropped from Tails' head in SA1 a0099_f000.png)
    tails_pal_rgb = load_jasc_pal(os.path.join(SA2_REF, "graphics/sa1/obj_palettes/pal_002.pal"))
    tails_head_path = os.path.join(TILES_DIR, "a0099_f000.png")
    if os.path.exists(tails_head_path):
        im = Image.open(tails_head_path)
        px = im.load()
        iw, ih = im.size
        min_x, min_y, max_x, max_y = iw, ih, -1, -1
        for y in range(ih):
            for x in range(iw):
                if (px[x, y] & 0xF) != 0:
                    min_x = min(min_x, x); min_y = min(min_y, y)
                    max_x = max(max_x, x); max_y = max(max_y, y)
        head_h = min(18, max_y - min_y + 1)
        head_w = min(20, max_x - min_x + 1)
        grid = [[0]*16 for _ in range(16)]
        for y in range(16):
            for x in range(16):
                sx = min_x + ((15 - x) * head_w) // 16
                sy = min_y + (y * head_h) // 16
                if 0 <= sx < iw and 0 <= sy < ih:
                    idx = px[sx, sy] & 0xF
                    if idx != 0:
                        r, g, b = tails_pal_rgb[idx]
                        grid[y][x] = map_pal_color_to_hud(r, g, b)
        for ty in (0, 8):
            for tx in (0, 8):
                for py in range(8):
                    for px_i in range(0, 8, 2):
                        c0 = grid[ty + py][tx + px_i]
                        c1 = grid[ty + py][tx + px_i + 1]
                        tiles.append((c0 & 0xF) | ((c1 & 0xF) << 4))
    else:
        tiles.extend(bytes(128))

    lines = []
    lines.append("\n@ ==========================================")
    lines.append("@ Sonic Advance 1 HUD Tiles & Palette (BG0 tile 624 = 0x270, pal 15)")
    lines.append("@ ==========================================")
    lines.append(".balign 4, 0")
    lines.append(".global gSonicHudGraphic")
    lines.append("gSonicHudGraphic:")
    lines.append("\t.4byte gSonicHudTiles-.")
    lines.append(f"\t.4byte {len(tiles)} | (624 << 22)")
    lines.append(f"\t.2byte {len(tiles)//4}, 0 @ BPP4")
    lines.append(".global gSonicHudPalette")
    lines.append("gSonicHudPalette:")
    lines.append("\t.4byte gSonicHudPalData-.")
    lines.append("\t.2byte 32")
    lines.append("\t.byte 0, 15 @ lz77=0, BG pal 15")
    lines.append(".balign 4, 0")
    lines.append(".global gSonicHudTiles")
    lines.append("gSonicHudTiles:")
    for off in range(0, len(tiles), 16):
        chunk = tiles[off:off+16]
        lines.append("\t.byte " + ",".join(f"0x{b:02x}" for b in chunk))
    lines.append(".balign 4, 0")
    lines.append(".global gSonicHudPalData")
    lines.append("gSonicHudPalData:")
    hud_pal555 = [rgb_to_rgb555(r, g, b) for r, g, b in HUD_PALETTE_RGB]
    lines.append("\t.2byte " + ",".join(f"0x{c:04x}" for c in hud_pal555))
    lines.append(".balign 4, 0")
    return "\n".join(lines)

def build_ringbox_sprite(sa1_pal_rgb):
    """Build a crisp 16x16 SA1 Ring Box monitor sprite using gSonicSpritePalette."""
    # Draw a classic Sonic Item Box (metallic gray frame + dark screen + golden ring inside)
    # Using Sonic pal_000 indices:
    #  0=trans, 1=light gray(180), 4=dark blue/outline, 6=pale yellow, 7=gold yellow,
    #  8=brown/gold shadow, 12=dark charcoal(32), 13=white, 14=mid gray(115)
    grid = [[0]*16 for _ in range(16)]
    for y in range(16):
        for x in range(16):
            if y == 0 or y == 15 or x == 0 or x == 15:
                grid[y][x] = 12  # black outline
            elif y == 1 or x == 1:
                grid[y][x] = 13  # white bevel highlight
            elif y == 14 or x == 14 or y == 13:
                grid[y][x] = 14  # gray bevel shadow
            elif y == 2 or x == 2 or x == 13 or y == 12:
                grid[y][x] = 1   # metallic gray casing
            else:
                grid[y][x] = 12  # dark CRT screen
    # Draw golden Ring inside screen (center 7.5, 7.0, radius ~3.5)
    ring_pixels = [
        (6,4,6),(7,4,7),(8,4,7),(9,4,6),
        (5,5,7),(6,5,6),(9,5,7),(10,5,8),
        (5,6,7),(10,6,8),
        (5,7,7),(10,7,8),
        (5,8,8),(10,8,8),
        (5,9,8),(6,9,7),(9,9,8),(10,9,8),
        (6,10,8),(7,10,7),(8,10,8),(9,10,8),
    ]
    for rx, ry, col in ring_pixels:
        grid[ry][rx] = col

    # Encode 16x16 -> 4 tiles (128 bytes)
    sb = bytearray()
    for ty in (0, 8):
        for tx in (0, 8):
            for py in range(8):
                for px_i in range(0, 8, 2):
                    c0 = grid[ty + py][tx + px_i]
                    c1 = grid[ty + py][tx + px_i + 1]
                    sb.append((c0 & 0xF) | ((c1 & 0xF) << 4))

    lines = []
    lines.append("\n@ ==========================================")
    lines.append("@ SA1 Ring Box Monitor Sprite (16x16, 4 tiles)")
    lines.append("@ ==========================================")
    lines.append(".balign 4, 0")
    lines.append(".global gSonicGraphicHeader_RINGBOX")
    lines.append("gSonicGraphicHeader_RINGBOX:")
    lines.append("\t.4byte gSonicSheet_RINGBOX_0-.")
    lines.append(f"\t.4byte {len(sb)} | (0 << 22)")
    lines.append(f"\t.2byte {len(sb)//4}, 0 @ BPP4")
    lines.append(".balign 4, 0")
    lines.append("gSonicSheet_RINGBOX_0:")
    for off in range(0, len(sb), 16):
        chunk = sb[off:off+16]
        lines.append("\t.byte " + ",".join(f"0x{b:02x}" for b in chunk))
    lines.append(".balign 4, 0")
    lines.append(".global gSonicMetaSprite_RINGBOX")
    lines.append("gSonicMetaSprite_RINGBOX:")
    lines.append("\t.2byte 4")
    lines.append("\t.byte 1, 0")
    # 16x16 (size_idx=1), tile 0, x=-8 (0xF8), y=-12 (0xF4 -> feet +4)
    lines.append("\t.2byte 0x1000")
    lines.append("\t.byte 248, 244")
    lines.append(".balign 4, 0")
    return "\n".join(lines)

def main():
    os.makedirs(os.path.dirname(OUT_PATH), exist_ok=True)
    sa1_pal_rgb = load_jasc_pal(PAL_PATH)
    sa1_pal_555 = [rgb_to_rgb555(r, g, b) for r, g, b in sa1_pal_rgb]
    tails_pal_rgb = load_jasc_pal(os.path.join(SA2_REF, "graphics/sa1/obj_palettes/pal_002.pal"))
    tails_pal_555 = [rgb_to_rgb555(r, g, b) for r, g, b in tails_pal_rgb]

    out = []
    out.append("@ Auto-generated by tools/convert_sa1_assets.py from SAT-R/sa2 (SA1)")
    out.append(".section .rodata")
    out.append(".balign 4, 0")
    out.append("")
    out.append(".global gSonicSpritePalette")
    out.append("gSonicSpritePalette:")
    out.append("\t.2byte " + ",".join(f"0x{c:04x}" for c in sa1_pal_555))
    out.append(".balign 4, 0")
    out.append(".global gTailsSpritePalette")
    out.append("gTailsSpritePalette:")
    out.append("\t.2byte " + ",".join(f"0x{c:04x}" for c in tails_pal_555))

    sonic_anims = [
        ("IDLE",       0,  13, [70, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6], True,  False),
        ("WALK",       4,   8, [5], True,  False),
        ("RUN",        5,   4, [3], True,  False),
        ("SPIN",       8,   4, [2], True,  True),
        ("SPINDASH",  18,   8, [2], True,  False),
        ("BRAKE",      9,   3, [4], False, False),
        ("CROUCH",     2,   5, [4], False, False),
        ("FALL",      10,   8, [4], True,  False),
        ("SOMERSAULT",52,  11, [2], False, False),
        ("SLIDE",     53,   6, [3], False, False),
        ("AIRDASH",   49,  10, [2], True,  False),
        ("HURT",      17,   2, [6], True,  False),
        ("DEAD",      21,   5, [5], False, False),
        ("WALL",      37,   4, [6], True,  False),
        ("DOOR",      29,   3, [6], False, False),
        ("RING",     707,   4, [4], True,  True),
    ]

    tails_anims = [
        ("TAILS_IDLE",     99,  8, [10], True,  False),
        ("TAILS_WALK",    103,  8, [5],  True,  False),
        ("TAILS_RUN",     104,  4, [3],  True,  False),
        ("TAILS_SPIN",    107,  4, [2],  True,  True),
        ("TAILS_SPINDASH",117,  6, [2],  True,  False),
        ("TAILS_BRAKE",   108,  4, [4],  False, False),
        ("TAILS_CROUCH",  101,  4, [4],  False, False),
        ("TAILS_FALL",    109,  6, [4],  True,  False),
        ("TAILS_SWIPE",   145,  8, [2],  False, False),
        ("TAILS_SLIDE",   108,  4, [3],  False, False),
        ("TAILS_FLY",     155,  8, [2],  True,  False),
        ("TAILS_HURT",    116,  2, [6],  True,  False),
        ("TAILS_DEAD",    120,  5, [5],  False, False),
        ("TAILS_WALL",    136,  4, [6],  True,  False),
        ("TAILS_DOOR",    128,  3, [6],  False, False),
    ]

    for name, aid, mf, durs, loop, cy in sonic_anims:
        out.append(convert_animation(name, aid, mf, durs, loop=loop, center_y=cy))
    for name, aid, mf, durs, loop, cy in tails_anims:
        out.append(convert_animation(name, aid, mf, durs, loop=loop, center_y=cy))

    out.append(build_ringbox_sprite(sa1_pal_rgb))
    out.append(build_hud_section(sa1_pal_rgb))

    with open(OUT_PATH, "w") as f:
        f.write("\n".join(out) + "\n")
    print(f"Wrote {OUT_PATH} ({os.path.getsize(OUT_PATH)} bytes)")

if __name__ == "__main__":
    main()
