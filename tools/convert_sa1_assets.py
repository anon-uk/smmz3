#!/usr/bin/env python3
"""
Converts Sonic Advance 1 sprites, palettes (Sonic + Ring/Monitor), Ring sprite,
Ring Box monitor sprite, and HUD tiles from SAT-R/sa2 into Mega Man Zero 3 (rmz3)
native assembly format (src/sonic/sonic_sprites.s).
"""
import glob
import os
from PIL import Image

# Usage: SA2_REF=/path/to/SAT-R/sa2 python3 tools/convert_sa1_assets.py
REPO_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SA2_REF = os.environ.get("SA2_REF", os.path.join(REPO_ROOT, "..", "sa2"))
TILES_DIR = os.path.join(SA2_REF, "graphics/sa1/obj_tiles/4bpp")
PAL_PATH = os.path.join(SA2_REF, "graphics/sa1/obj_palettes/pal_000.pal")
OUT_PATH = os.path.join(REPO_ROOT, "src/sonic/sonic_sprites.s")

# rmz3 SUBSPRITE_SIZE index table (must match include/motion.h / tools/dev/metasprite.ts)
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

def load_ring_palette():
    """Extract authentic SA1 golden Ring palette from a0707_f000.png + metallic Monitor grays in 11..15."""
    im = Image.open(os.path.join(TILES_DIR, "a0707_f000.png"))
    pal = im.getpalette()
    colors = []
    for i in range(16):
        colors.append((pal[i * 3], pal[i * 3 + 1], pal[i * 3 + 2]))
    # Indices 11..15 are unused by a0707; populate with crisp Sonic Monitor casing grays!
    colors[11] = (24, 24, 32)     # 11: CRT dark screen / outline black
    colors[12] = (72, 80, 96)     # 12: dark metallic bevel shadow
    colors[13] = (144, 152, 168)  # 13: mid metallic casing
    colors[14] = (208, 216, 224)  # 14: light metallic bevel
    colors[15] = (248, 248, 255)  # 15: bright specular highlight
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
    """Choose a compact OAM layout covering (bw, bh) up to 48x48 (<= 36 tiles, fits in Zero's 48-tile VRAM slot)."""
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
    if bw <= 48 and bh <= 40:
        return [(0, 0, 32, 32), (32, 0, 16, 32), (0, 32, 32, 8), (32, 32, 16, 8)]
    # Up to 48x48 (36 tiles)
    return [(0, 0, 32, 32), (32, 0, 16, 32), (0, 32, 32, 16), (32, 32, 16, 16)]

def convert_animation(name, anim_id, frame_indices, durations, loop=True, center_y=False):
    all_files = sorted(glob.glob(os.path.join(TILES_DIR, f"a{anim_id:04d}_f*.png")))
    if not all_files:
        raise RuntimeError(f"No frames found for anim {anim_id}")

    # Build unique sheet list for referenced frame indices
    unique_fidxs = []
    for fi in frame_indices:
        if fi < len(all_files) and fi not in unique_fidxs:
            unique_fidxs.append(fi)

    sheets_bytes = []
    metasprites = []  # indexed by sheet_idx
    fidx_to_sheet = {}

    for fi in unique_fidxs:
        fpath = all_files[fi]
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

        # Anchor horizontally to canvas center (eliminates per-frame bounding-box jitter),
        # nudging only if non-zero pixels would extend past total_w.
        crop_x0 = (iw - total_w) // 2
        if crop_x0 > min_x:
            crop_x0 = min_x
        if crop_x0 + total_w < max_x + 1:
            crop_x0 = (max_x + 1) - total_w

        if center_y:
            crop_y0 = min_y - (total_h - bh) // 2
        else:
            # Align bottom of Sonic's feet (max_y + 1) flush to bottom of total_h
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

        sheet_idx = len(sheets_bytes)
        fidx_to_sheet[fi] = sheet_idx
        sheets_bytes.append(bytes(sheet_data))
        metasprites.append((sheet_idx, subsprites))

    # Build assembly
    lines = []
    lines.append(f"\n@ ==========================================")
    lines.append(f"@ Sonic Animation: {name} (SA1 a{anim_id:04d}, {len(sheets_bytes)} unique sheets)")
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

    # Metasprite table
    lines.append(".balign 4, 0")
    lines.append(f".global gSonicMetaSprite_{name}")
    lines.append(f"gSonicMetaSprite_{name}:")
    num_sheets = len(metasprites)
    sub_sizes = [len(subs) * 4 for _, subs in metasprites]
    for i, (sheet_idx, subs) in enumerate(metasprites):
        ofs = 4 * num_sheets + sum(sub_sizes[:i])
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
    for step_i, fi in enumerate(frame_indices):
        if fi not in fidx_to_sheet:
            continue
        sidx = fidx_to_sheet[fi]
        dur = durations[step_i] if step_i < len(durations) else durations[-1]
        lines.append(f"\t.byte {sidx}, {dur}")
    if loop is not False and loop is not None:
        target = 0 if loop is True else loop
        lines.append(f"\t.byte {target}, 254 @ AC_GOTO {target}")
    else:
        lines.append("\t.byte 0, 255 @ AC_TERMINATOR")
    lines.append(".balign 4, 0")
    return "\n".join(lines)


# Crisp 8x8 bitmap font for SA1 HUD (BG palette 15)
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
    grid = [[0]*8 for _ in range(8)]
    pat = FONT_5X6[ch]
    for y in range(6):
        for x in range(5):
            if pat[y][x] == '1':
                grid[y + 1][x + 1] = col_top if y < 3 else col_bot
    out = [row[:] for row in grid]
    for y in range(8):
        for x in range(8):
            if grid[y][x] == 0:
                for dy, dx in [(-1,0),(1,0),(0,-1),(0,1),(1,1)]:
                    ny, nx = y + dy, x + dx
                    if 0 <= ny < 8 and 0 <= nx < 8 and grid[ny][nx] != 0:
                        out[y][x] = 1
                        break
    b = bytearray()
    for y in range(8):
        for x in range(0, 8, 2):
            b.append((out[y][x] & 0xF) | ((out[y][x+1] & 0xF) << 4))
    return bytes(b)

# Vanilla HUD palette (BG palette 0 during stages)
VANILLA_HUD_PAL_RGB = [
    (0, 0, 0),
    (248, 248, 248),
    (112, 112, 112),
    (8, 8, 8),
    (248, 128, 128),
    (248, 248, 80),
    (96, 248, 128),
    (0, 160, 56),
    (128, 64, 64),
    (152, 248, 224),
    (80, 160, 232),
    (80, 80, 160),
    (224, 56, 80),
    (184, 72, 8),
    (104, 32, 32),
    (168, 168, 152),
]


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

def build_hud_section(sa1_pal_rgb):
    tiles = bytearray()
    for d in "0123456789":
        tiles.extend(render_glyph_tile(d, 2, 3))
    for d in "0123456789":
        tiles.extend(render_glyph_tile(d, 6, 7))
    tiles.extend(render_glyph_tile(':', 4, 5))
    tiles.extend(render_glyph_tile('.', 4, 5))
    tiles.extend(render_glyph_tile('x', 4, 5))
    for ch in "SCORE":
        tiles.extend(render_glyph_tile(ch, 4, 5))
    for ch in "TIME":
        tiles.extend(render_glyph_tile(ch, 4, 5))
    for ch in "RINGS":
        tiles.extend(render_glyph_tile(ch, 4, 5))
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

    # Every BG palette slot is used by some stage (15 by stages 3/4/7/9), so the
    # HUD draws with the vanilla HUD palette (BG palette 0, same in all stages)
    # instead of loading its own: remap the design colors to it.
    remap = [0] * 16
    explicit = {1: 3, 2: 1, 3: 15, 4: 5, 5: 13, 6: 12, 7: 14}  # outline, white, silver, yellow label, label shade, red flash
    for i in range(1, 16):
        if i in explicit:
            remap[i] = explicit[i]
        else:
            r, g, b = HUD_PALETTE_RGB[i]
            remap[i] = min(range(1, 16), key=lambda j: (r - VANILLA_HUD_PAL_RGB[j][0])**2 + (g - VANILLA_HUD_PAL_RGB[j][1])**2 + (b - VANILLA_HUD_PAL_RGB[j][2])**2)
    tiles = bytearray((remap[t & 0xF]) | (remap[t >> 4] << 4) for t in tiles)

    lines = []
    lines.append("\n@ ==========================================")
    lines.append("@ Sonic Advance 1 HUD Tiles (BG0 tile 624 = 0x270, vanilla HUD palette = BG pal 0)")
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
    lines.append("\t.byte 0, 1 @ lz77=0, BG pal 1 (unused: the HUD uses the vanilla HUD palette)")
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

def build_ringbox_sprite():
    """Build a crisp 16x16 SA1 Ring Box monitor sprite using gSonicRingPalette (OBJ pal 1)."""
    # gSonicRingPalette indices:
    #   1=white, 2=pale gold, 3=bright yellow, 4=rich gold, 6=warm orange, 7=amber, 8=bronze
    #   11=CRT black/outline, 12=dark metallic, 13=mid metallic, 14=light metallic, 15=specular white
    grid = [[0]*16 for _ in range(16)]
    for y in range(16):
        for x in range(16):
            if y == 0 or y == 15 or x == 0 or x == 15:
                grid[y][x] = 11  # black outline
            elif y == 1 or x == 1:
                grid[y][x] = 15  # bright bevel highlight
            elif y == 14 or x == 14 or y == 13:
                grid[y][x] = 12  # dark metallic bevel shadow
            elif y == 2 or x == 2 or x == 13 or y == 12:
                grid[y][x] = 14 if (y == 2 or x == 2) else 13  # metallic casing
            else:
                grid[y][x] = 11  # dark CRT screen
    # Draw gleaming golden SA1 Ring inside monitor screen
    ring_pixels = [
        (6,4,2),(7,4,3),(8,4,3),(9,4,2),
        (5,5,3),(6,5,1),(9,5,4),(10,5,6),
        (5,6,3),(10,6,6),
        (5,7,4),(10,7,7),
        (5,8,6),(10,8,7),
        (5,9,6),(6,9,4),(9,9,7),(10,9,8),
        (6,10,7),(7,10,4),(8,10,6),(9,10,8),
    ]
    for rx, ry, col in ring_pixels:
        grid[ry][rx] = col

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
    lines.append("@ SA1 Ring Box Monitor Sprite (16x16, 4 tiles, OBJ pal 1)")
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
    # 16x16 (size_idx=1), tile 0, x=-8 (248), y=-12 (244 -> bottom flush with ground at +4)
    lines.append("\t.2byte 0x1000")
    lines.append("\t.byte 248, 244")
    lines.append(".balign 4, 0")
    return "\n".join(lines)

MUGSHOT_PATH = os.path.join(REPO_ROOT, "graphics/sonic/mugshot.png")


def build_mugshot():
    """Replace Zero's 48x48 dialog portrait with Sonic's head (SA1 idle frame, 2x, facing right)."""
    src = Image.open(os.path.join(TILES_DIR, "a0000_f000.png"))
    head = src.crop((7, 5, 31, 29))  # 24x24 around Sonic's head
    head = head.resize((48, 48), Image.NEAREST).transpose(Image.FLIP_LEFT_RIGHT)
    out = Image.new("P", (48, 48), 0)
    out.putpalette(src.getpalette()[:48] + [0] * (768 - 48))
    out.paste(head, (0, 0))
    out.save(MUGSHOT_PATH)
    print(f"Wrote {MUGSHOT_PATH}")


MENU_PORTRAIT_PATH = os.path.join(REPO_ROOT, "graphics/sonic/menu_portrait.png")


def build_menu_portrait():
    """Sonic's head on the navy grid of the pause menu status panel (48x48, palette 5).

    Uses the dialog mugshot's colors; unused slots 7/10/11 hold the panel colors.
    """
    mug = Image.open(MUGSHOT_PATH)
    pal = mug.getpalette()[:48]
    NAVY, GRID, EDGE = 7, 10, 11
    pal[NAVY * 3:NAVY * 3 + 3] = [8, 40, 88]
    pal[GRID * 3:GRID * 3 + 3] = [16, 80, 128]
    pal[EDGE * 3:EDGE * 3 + 3] = [72, 176, 208]
    out = Image.new("P", (48, 48), NAVY)
    out.putpalette(pal + [0] * (768 - 48))
    for y in range(48):
        for x in range(48):
            if x % 16 == 15 or y % 16 == 15:
                out.putpixel((x, y), GRID)
    for y in range(48):
        for x in range(48):
            c = mug.getpixel((x, y))
            if c != 0:
                out.putpixel((x, y), c)
    out.save(MENU_PORTRAIT_PATH)
    print(f"Wrote {MENU_PORTRAIT_PATH}")


def main():
    os.makedirs(os.path.dirname(OUT_PATH), exist_ok=True)
    sa1_pal_rgb = load_jasc_pal(PAL_PATH)
    sa1_pal_555 = [rgb_to_rgb555(r, g, b) for r, g, b in sa1_pal_rgb]
    ring_pal_rgb = load_ring_palette()
    ring_pal_555 = [rgb_to_rgb555(r, g, b) for r, g, b in ring_pal_rgb]

    out = []
    out.append("@ Auto-generated by tools/convert_sa1_assets.py from SAT-R/sa2 (SA1)")
    out.append(".section .rodata")
    out.append(".balign 4, 0")
    out.append("")
    out.append(".global gSonicSpritePalette")
    out.append("gSonicSpritePalette:")
    out.append("\t.2byte " + ",".join(f"0x{c:04x}" for c in sa1_pal_555))
    out.append(".balign 4, 0")
    out.append(".global gSonicRingPalette")
    out.append("gSonicRingPalette:")
    out.append("\t.2byte " + ",".join(f"0x{c:04x}" for c in ring_pal_555))

    # (name, sa1_anim_id, frame_indices, durations, loop, center_y)
    sonic_anims = [
        # Authentic calm standing + subtle breathing + natural blink (no erratic jumping!)
        ("IDLE",       0,  [0, 1, 2, 3, 2, 1, 0, 6, 7, 8, 9, 6],
                           [36, 8, 8, 10, 8, 8, 28, 6, 5, 5, 5, 6], True, False),
        ("WALK",       4,  list(range(8)),  [5], True,  False),
        ("RUN",        5,  list(range(4)),  [3], True,  False),
        ("SPIN",       8,  list(range(4)),  [2], True,  True),
        ("SPINDASH",  18,  list(range(8)),  [2], True,  False),
        ("BRAKE",      9,  list(range(3)),  [4], False, False),
        ("CROUCH",     3,  list(range(4)),  [4], False, False),
        ("LOOKUP",     2,  list(range(5)),  [4], False, False),
        ("FALL",      10,  list(range(8)),  [4], True,  False),
        ("SOMERSAULT",52,  list(range(11)), [2], False, False),
        ("SLIDE",     53,  list(range(6)),  [3], False, False),
        ("AIRDASH",   49,  list(range(10)), [2], True,  False),
        ("HURT",      17,  list(range(2)),  [6], True,  False),
        ("DEAD",      21,  list(range(5)),  [5], False, False),
        ("WALL",      37,  list(range(4)),  [6], True,  False),
        # Sonic seen from behind (SA1 a0025): entering 3D doors / background exits
        ("DOOR",      25,  list(range(4)),  [6], True,  False),
        ("RING",     707,  list(range(4)),  [4], True,  True),
    ]

    for name, aid, fidxs, durs, loop, cy in sonic_anims:
        out.append(convert_animation(name, aid, fidxs, durs, loop=loop, center_y=cy))

    out.append(build_ringbox_sprite())
    out.append(build_hud_section(sa1_pal_rgb))
    build_mugshot()
    build_menu_portrait()

    with open(OUT_PATH, "w") as f:
        f.write("\n".join(out) + "\n")
    print(f"Wrote {OUT_PATH} ({os.path.getsize(OUT_PATH)} bytes)")

if __name__ == "__main__":
    main()
