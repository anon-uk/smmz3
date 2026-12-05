#!/usr/bin/env python3
"""
Converts Sonic Advance 1 m4a sound effects from SAT-R/sa2 into a self-contained
assembly file (src/sonic/sonic_sfx.s) for rmz3's m4a sound engine.
"""
import os
import re
import struct
import subprocess
import tempfile

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SA2_REF = os.environ.get("SA2_REF", os.path.join(REPO_ROOT, "..", "sa2"))
MID_DIR = os.path.join(SA2_REF, "sound/sa1/songs/midi")
VG_DIR = os.path.join(SA2_REF, "sound/sa1/voicegroups")
DS_INC = os.path.join(SA2_REF, "sound/sa1/direct_sound_data.inc")
PW_INC = os.path.join(SA2_REF, "sound/sa1/programmable_wave_data.inc")
MID2AGB = os.path.join(REPO_ROOT, "tools/mid2agb/mid2agb")
OUT_PATH = os.path.join(REPO_ROOT, "src/sonic/sonic_sfx.s")

# (name, song_num, voicegroup, prio, vol)
SFX_LIST = [
    ("RING",         102, 4, 20, 100),
    ("SPIN",         109, 4, 20, 110),
    ("SPINDASH",     110, 0, 20, 85),
    ("BRAKE",        115, 0, 20, 85),
    ("JUMP",         116, 0, 20, 90),
    ("RINGS_LOST",   118, 4, 20, 127),
    ("HURT",         119, 0, 20, 127),
    ("TAILS_FLY",    120, 5, 20, 120),
    ("TAIL_SWIPE",   121, 5, 20, 110),
    ("SPINDASH_REV", 122, 5, 20, 120),
    ("GOAL",         135, 4, 20, 120),
    ("ITEM_BOX",     138, 0, 20, 127),
    ("SHIELD",       168, 0, 20, 100),
]

def parse_direct_sound_map():
    """Map symbol name -> .bin/.aif path in sa2-ref."""
    mapping = {}
    with open(DS_INC) as f:
        cur_sym = None
        for line in f:
            m = re.match(r"^\s*([A-Za-z0-9_]+):\s*$", line)
            if m:
                cur_sym = m.group(1)
            m2 = re.search(r'\.incbin\s+"([^"]+)"', line)
            if m2 and cur_sym:
                mapping[cur_sym] = m2.group(1)
                cur_sym = None
    return mapping

def read_aiff_to_gba_wavedata(aif_path):
    """Parse AIFF file and return GBA m4a WaveData bytes (16-byte header + signed 8-bit PCM)."""
    with open(aif_path, "rb") as f:
        data = f.read()
    if data[:4] != b"FORM" or data[8:12] != b"AIFF":
        raise RuntimeError(f"Not an AIFF file: {aif_path}")
    pos = 12
    num_frames = 0
    sample_size = 8
    sample_rate = 13379.0
    loop_start = 0
    loop_end = 0
    has_loop = False
    pcm = b""
    markers = {}
    while pos + 8 <= len(data):
        ck_id = data[pos:pos+4]
        ck_sz = struct.unpack(">I", data[pos+4:pos+8])[0]
        ck_data = data[pos+8:pos+8+ck_sz]
        pos += 8 + ck_sz + (ck_sz & 1)
        if ck_id == b"COMM":
            ch, num_frames, sample_size = struct.unpack(">hIh", ck_data[:8])
            # 80-bit IEEE extended float for sample rate
            exp = struct.unpack(">H", ck_data[8:10])[0]
            mant = struct.unpack(">Q", ck_data[10:18])[0]
            e = (exp & 0x7FFF) - 16383
            sample_rate = mant * (2.0 ** (e - 63))
        elif ck_id == b"MARK":
            n_m = struct.unpack(">H", ck_data[:2])[0]
            mp = 2
            for _ in range(n_m):
                mid, mpos = struct.unpack(">HI", ck_data[mp:mp+6])
                mlen = ck_data[mp+6]
                mp += 7 + mlen + ((mlen + 1) & 1)
                markers[mid] = mpos
        elif ck_id == b"INST":
            play_mode, begin_id, end_id = struct.unpack(">HHH", ck_data[8:14])
            if play_mode != 0 and begin_id in markers and end_id in markers:
                has_loop = True
                loop_start = markers[begin_id]
                loop_end = markers[end_id]
        elif ck_id == b"SSND":
            offset, block_size = struct.unpack(">II", ck_data[:8])
            raw = ck_data[8 + offset:]
            if sample_size == 8:
                pcm = raw[:num_frames]
            elif sample_size == 16:
                out = bytearray()
                for i in range(0, min(len(raw), num_frames * 2), 2):
                    s16 = struct.unpack(">h", raw[i:i+2])[0]
                    out.append((s16 >> 8) & 0xFF)
                pcm = bytes(out)
    if has_loop and loop_end > 0:
        size = loop_end
    else:
        size = len(pcm)
    # GBA WaveData: u16 type(0), u16 status(0x4000 if looped), u32 freq (rate * 1024), u32 loopStart, u32 size
    status = 0x4000 if has_loop else 0x0000
    freq = int(round(sample_rate * 1024.0))
    hdr = struct.pack("<HHIII", 0, status, freq, loop_start, size)
    # Add 1 extra byte for loop interpolation as required by m4a
    pad = pcm[loop_start:loop_start+1] if (has_loop and loop_start < len(pcm)) else b"\x00"
    return hdr + pcm[:size] + pad

def parse_voicegroup(vg_num):
    path = os.path.join(VG_DIR, f"voicegroup{vg_num:03d}.inc")
    voices = []
    with open(path) as f:
        for line in f:
            s = line.strip()
            if s.startswith("voice_"):
                # strip trailing comment
                s = s.split("@")[0].strip()
                voices.append(s)
    return voices

def main():
    ds_map = parse_direct_sound_map()
    vgs = {g: parse_voicegroup(g) for g in (0, 4, 5)}

    out = []
    out.append("@ Auto-generated by tools/convert_sa1_sfx.py from SAT-R/sa2 (SA1)")
    out.append('.include "MPlayDef.s"')
    out.append("""
	.macro _s_ds base_midi_key, pan, sample_data_pointer, attack, decay, sustain, release
	.byte \\base_midi_key, 0
	.if \\pan != 0
	.byte (0x80 | \\pan)
	.else
	.byte 0
	.endif
	.balign 4, 0
	.4byte \\sample_data_pointer
	.byte \\attack, \\decay, \\sustain, \\release
	.endm

	.macro voice_directsound base_midi_key, pan, sample_data_pointer, attack, decay, sustain, release
	.byte 0
	_s_ds \\base_midi_key, \\pan, \\sample_data_pointer, \\attack, \\decay, \\sustain, \\release
	.endm

	.macro voice_directsound_no_resample base_midi_key, pan, sample_data_pointer, attack, decay, sustain, release
	.byte 8
	_s_ds \\base_midi_key, \\pan, \\sample_data_pointer, \\attack, \\decay, \\sustain, \\release
	.endm

	.macro voice_directsound_alt base_midi_key, pan, sample_data_pointer, attack, decay, sustain, release
	.byte 16
	_s_ds \\base_midi_key, \\pan, \\sample_data_pointer, \\attack, \\decay, \\sustain, \\release
	.endm

	.macro _s_sq1 type, sweep, duty_cycle, attack, decay, sustain, release
	.byte \\type, 60, 0, \\sweep
	.balign 4, 0
	.byte (\\duty_cycle & 0x3), 0, 0, 0
	.byte (\\attack & 0x7), (\\decay & 0x7), (\\sustain & 0xF), (\\release & 0x7)
	.endm

	.macro voice_square_1 sweep, duty_cycle, attack, decay, sustain, release
	_s_sq1 1, \\sweep, \\duty_cycle, \\attack, \\decay, \\sustain, \\release
	.endm

	.macro voice_square_1_alt sweep, duty_cycle, attack, decay, sustain, release
	_s_sq1 9, \\sweep, \\duty_cycle, \\attack, \\decay, \\sustain, \\release
	.endm

	.macro _s_sq2 type, duty_cycle, attack, decay, sustain, release
	.byte \\type, 60, 0, 0
	.balign 4, 0
	.byte (\\duty_cycle & 0x3), 0, 0, 0
	.byte (\\attack & 0x7), (\\decay & 0x7), (\\sustain & 0xF), (\\release & 0x7)
	.endm

	.macro voice_square_2 duty_cycle, attack, decay, sustain, release
	_s_sq2 2, \\duty_cycle, \\attack, \\decay, \\sustain, \\release
	.endm

	.macro voice_square_2_alt duty_cycle, attack, decay, sustain, release
	_s_sq2 10, \\duty_cycle, \\attack, \\decay, \\sustain, \\release
	.endm

	.macro _s_pw type, wave_samples_pointer, attack, decay, sustain, release
	.byte \\type, 60, 0, 0
	.balign 4, 0
	.4byte \\wave_samples_pointer
	.byte (\\attack & 0x7), (\\decay & 0x7), (\\sustain & 0xF), (\\release & 0x7)
	.endm

	.macro voice_programmable_wave wave_samples_pointer, attack, decay, sustain, release
	_s_pw 3, \\wave_samples_pointer, \\attack, \\decay, \\sustain, \\release
	.endm

	.macro voice_programmable_wave_alt wave_samples_pointer, attack, decay, sustain, release
	_s_pw 11, \\wave_samples_pointer, \\attack, \\decay, \\sustain, \\release
	.endm

	.macro _s_noise type, unk1, unk2, unk3, period, attack, decay, sustain, release
	.byte \\type, \\unk1, \\unk2, \\unk3
	.balign 4, 0
	.byte (\\period & 0x1), 0, 0, 0
	.byte (\\attack & 0x7), (\\decay & 0x7), (\\sustain & 0xF), (\\release & 0x7)
	.endm

	.macro voice_noise unk1, unk2, unk3, period, attack, decay, sustain, release
	_s_noise 4, \\unk1, \\unk2, \\unk3, \\period, \\attack, \\decay, \\sustain, \\release
	.endm

	.macro voice_noise_alt unk1, unk2, unk3, period, attack, decay, sustain, release
	_s_noise 12, \\unk1, \\unk2, \\unk3, \\period, \\attack, \\decay, \\sustain, \\release
	.endm
""")
    out.append(".section .rodata")
    out.append(".balign 4, 0")
    out.append("")

    used_voices = {0: set(), 4: set(), 5: set()}
    used_samples = {}  # sym -> gba wavedata bytes
    used_progwaves = set()
    song_blocks = []

    with tempfile.TemporaryDirectory() as tmp:
        for name, snum, vg, prio, vol in SFX_LIST:
            mid = os.path.join(MID_DIR, f"song{snum:03d}.mid")
            s_out = os.path.join(tmp, f"song{snum:03d}.s")
            cmd = [MID2AGB, mid, s_out, "-E", "-R0", f"-G{vg}", f"-P{prio}", f"-V{vol}"]
            subprocess.run(cmd, check=True)
            with open(s_out) as f:
                txt = f.read()

            # Rewrite labels to unique sonic_sfx_<name> namespace and replace voicegroup reference
            sym_prefix = f"sonic_sfx_{name}"
            txt = txt.replace('.include "MPlayDef.s"', "")
            txt = txt.replace(f"voicegroup{vg:03d}", f"gSonicSfxVG_{vg}")
            txt = txt.replace(f"song{snum:03d}", sym_prefix)
            # Find referenced VOICE indices
            for m in re.finditer(r"VOICE\s*,\s*(\d+)", txt):
                used_voices[vg].add(int(m.group(1)))
            # Strip .end directive at bottom of mid2agb output!
            txt = re.sub(r"^\s*\.end\s*$", "", txt, flags=re.MULTILINE)
            song_blocks.append((name, sym_prefix, txt))

    # Emit compact voicegroups for 0, 4, 5
    for vg in (0, 4, 5):
        if not used_voices[vg]:
            continue
        max_v = max(used_voices[vg])
        out.append(".balign 4, 0")
        out.append(f"gSonicSfxVG_{vg}:")
        for idx in range(max_v + 1):
            if idx in used_voices[vg] and idx < len(vgs[vg]):
                v = vgs[vg][idx]
                # Check if directsound references a sample symbol
                m = re.match(r"^(voice_directsound(?:_no_resample|_alt)?)\s+([^,]+),\s*([^,]+),\s*([A-Za-z0-9_]+),\s*(.+)$", v)
                if m:
                    macro, key, pan, sym, adsr = m.groups()
                    new_sym = f"gSonicSample_{sym}"
                    if sym not in used_samples:
                        rel = ds_map.get(sym)
                        if rel is None:
                            raise RuntimeError(f"Sample {sym} not found in direct_sound_data.inc")
                        bin_path = os.path.join(SA2_REF, rel)
                        aif_path = os.path.splitext(bin_path)[0] + ".aif"
                        if os.path.exists(bin_path):
                            with open(bin_path, "rb") as sf:
                                used_samples[sym] = sf.read()
                        elif os.path.exists(aif_path):
                            used_samples[sym] = read_aiff_to_gba_wavedata(aif_path)
                        else:
                            raise RuntimeError(f"Missing sample file: {bin_path} / {aif_path}")
                    out.append(f"\t{macro} {key}, {pan}, {new_sym}, {adsr}")
                else:
                    # Programmable wave / square / noise
                    mpw = re.match(r"^(voice_programmable_wave)\s+([^,]+),\s*([^,]+),\s*([A-Za-z0-9_]+),\s*(.+)$", v)
                    if mpw:
                        macro, key, pan, sym, rest = mpw.groups()
                        used_progwaves.add(sym)
                        out.append(f"\t{macro} {key}, {pan}, gSonicPW_{sym}, {rest}")
                    else:
                        out.append(f"\t{v}")
            else:
                out.append("\tvoice_square_1 0, 0, 0, 0, 0, 0")
        out.append("")

    # Emit programmable wave data if referenced
    if used_progwaves and os.path.exists(PW_INC):
        with open(PW_INC) as f:
            pw_lines = f.readlines()
        cur = None
        for line in pw_lines:
            m = re.match(r"^\s*([A-Za-z0-9_]+):\s*$", line)
            if m:
                cur = m.group(1) if m.group(1) in used_progwaves else None
                if cur:
                    out.append(".balign 4, 0")
                    out.append(f"gSonicPW_{cur}:")
                continue
            if cur and ".byte" in line:
                out.append("\t" + line.strip())

    # Emit DirectSound samples
    for sym, wdata in used_samples.items():
        out.append(".balign 4, 0")
        out.append(f"gSonicSample_{sym}:")
        for off in range(0, len(wdata), 16):
            chunk = wdata[off:off+16]
            out.append("\t.byte " + ",".join(f"0x{b:02x}" for b in chunk))
        out.append("")

    # Emit songs
    for name, sym_prefix, txt in song_blocks:
        out.append(f"@ --- SFX: {name} ---")
        out.append(txt)
        out.append("")

    # Emit pointer table
    out.append(".balign 4, 0")
    out.append(".global gSonicSfxHeaders")
    out.append("gSonicSfxHeaders:")
    for name, sym_prefix, _ in song_blocks:
        out.append(f"\t.4byte {sym_prefix}")
    out.append("")

    with open(OUT_PATH, "w") as f:
        f.write("\n".join(out) + "\n")
    print(f"Wrote {OUT_PATH} ({os.path.getsize(OUT_PATH)} bytes, {len(used_samples)} samples)")

if __name__ == "__main__":
    main()
