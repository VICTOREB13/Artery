# Generates assets/brand/artery.ico (16, 24, 32, 48, 64, 128, 256 px RGBA) via Python Pillow.
# Optionally compiles assets/brand/artery_icon.rc with windres.exe or embeds into an .exe via rcedit.

param(
    [string]$OutIco = "",
    [string]$RcPath = "",
    [string]$WindresPath = "C:\TDM-GCC-64\bin\windres.exe",
    [switch]$CompileResource,
    [string]$ObjOut = "",
    [string]$ResOut = "",
    [string]$EmbedExe = ""
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
$brandDir = Join-Path $repoRoot "assets\brand"
if ([string]::IsNullOrWhiteSpace($OutIco)) {
    $OutIco = Join-Path $brandDir "artery.ico"
}
if ([string]::IsNullOrWhiteSpace($RcPath)) {
    $RcPath = Join-Path $brandDir "artery_icon.rc"
}

$outParent = Split-Path -Parent $OutIco
if (-not [string]::IsNullOrWhiteSpace($outParent) -and -not (Test-Path $outParent)) {
    New-Item -ItemType Directory -Force -Path $outParent | Out-Null
}

$pyCode = @'
import io
import math
import struct
import sys
from PIL import Image, ImageDraw

SIZES = [16, 24, 32, 48, 64, 128, 256]

def cubic_pts(p0, p1, p2, p3, steps=140):
    pts = []
    for i in range(steps + 1):
        t = i / steps
        u = 1.0 - t
        x = u*u*u*p0[0] + 3*u*u*t*p1[0] + 3*u*t*t*p2[0] + t*t*t*p3[0]
        y = u*u*u*p0[1] + 3*u*u*t*p1[1] + 3*u*t*t*p2[1] + t*t*t*p3[1]
        pts.append((x, y))
    return pts

def stroke_tapered(draw, pts, w_start, w_end, color_start, color_end):
    n = len(pts) - 1
    for i, (x, y) in enumerate(pts):
        t = i / max(1, n)
        w = w_start + (w_end - w_start) * (t ** 0.85)
        r = max(0.5, w * 0.5)
        col = tuple(int(round(color_start[k] + (color_end[k] - color_start[k]) * t)) for k in range(4))
        draw.ellipse((x - r, y - r, x + r, y + r), fill=col)

def make_squircle_bg(dim, pad, radius, border_w):
    # Vertical subtle obsidian gradient #141013 -> #070709
    grad = Image.new("RGBA", (dim, dim), (0, 0, 0, 0))
    gp = grad.load()
    for y in range(dim):
        t = y / max(1, dim - 1)
        r = int(round(20 * (1 - t) + 7 * t))
        g = int(round(16 * (1 - t) + 7 * t))
        b = int(round(19 * (1 - t) + 9 * t))
        for x in range(dim):
            gp[x, y] = (r, g, b, 255)

    mask = Image.new("L", (dim, dim), 0)
    md = ImageDraw.Draw(mask)
    md.rounded_rectangle((pad, pad, dim - pad - 1, dim - pad - 1), radius=radius, fill=255)

    base = Image.new("RGBA", (dim, dim), (0, 0, 0, 0))
    base.paste(grad, (0, 0), mask)

    # Radial crimson pulse glow centered at junction (50%, 53%)
    cx = dim * 0.5
    cy = dim * 0.53125
    max_r = dim * 0.48
    step = 4
    small_w = dim // step
    g_small = Image.new("RGBA", (small_w, small_w), (0, 0, 0, 0))
    sp = g_small.load()
    for sy in range(small_w):
        py = (sy + 0.5) * step
        for sx in range(small_w):
            px = (sx + 0.5) * step
            d = math.hypot(px - cx, py - cy) / max_r
            if d < 1.0:
                a = ((1.0 - d) ** 2.15) * 0.42
                sp[sx, sy] = (255, 43, 69, int(round(a * 255)))
    glow = g_small.resize((dim, dim), Image.Resampling.BILINEAR)
    base = Image.composite(Image.alpha_composite(base, glow), base, mask)

    # Subtle top glass rim sheen
    sheen = Image.new("RGBA", (dim, dim), (0, 0, 0, 0))
    sd = ImageDraw.Draw(sheen)
    half_b = max(1, int(round(border_w * 0.5)))
    sd.rounded_rectangle(
        (pad + half_b, pad + half_b, dim - pad - half_b - 1, dim - pad - half_b - 1),
        radius=max(1, radius - half_b),
        outline=(43, 32, 36, 255),
        width=max(1, int(round(border_w))),
    )
    base = Image.alpha_composite(base, sheen)
    return base, mask

def render_master(target_size):
    dim = 1024
    s = dim / 256.0
    small_boost = 1.28 if target_size <= 16 else (1.14 if target_size <= 24 else 1.0)
    pad = (2 if target_size <= 24 else 6) * s
    radius = 56 * s
    border_w = (4.5 if target_size <= 16 else (3.5 if target_size <= 24 else 2.2)) * s

    base, mask = make_squircle_bg(dim, pad, radius, border_w)

    def sc(x, y):
        return (x * s, y * s)

    c_deep = (202, 22, 48, 255)
    c_main = (255, 43, 69, 255)
    c_tip  = (255, 92, 112, 255)

    # Separate RGBA layers so translucent strokes alpha-composite cleanly instead of punching alpha holes
    halo_layer = Image.new("RGBA", (dim, dim), (0, 0, 0, 0))
    hd = ImageDraw.Draw(halo_layer)
    hx, hy = sc(128, 136)
    halo_r = 30 * s * small_boost
    hd.ellipse((hx - halo_r, hy - halo_r, hx + halo_r, hy + halo_r), fill=(255, 43, 69, 70))

    vessels = Image.new("RGBA", (dim, dim), (0, 0, 0, 0))
    vd = ImageDraw.Draw(vessels)
    # Central arterial trunk rising from base (slightly tapered bottom -> flared junction)
    stem_pts = cubic_pts(sc(128, 198), sc(128, 178), sc(128, 158), sc(128, 134), steps=90)
    stroke_tapered(vd, stem_pts, 18.5 * s * small_boost, 32.0 * s * small_boost, c_deep, c_main)
    # Graceful sweeping outer side branches (thick base -> sleek tapered tips)
    left_outer = cubic_pts(sc(128, 150), sc(94, 146), sc(68, 128), sc(48, 94), steps=140)
    right_outer = cubic_pts(sc(128, 150), sc(162, 146), sc(188, 128), sc(208, 94), steps=140)
    stroke_tapered(vd, left_outer, 20.0 * s * small_boost, 5.2 * s * small_boost, c_deep, c_tip)
    stroke_tapered(vd, right_outer, 20.0 * s * small_boost, 5.2 * s * small_boost, c_deep, c_tip)
    # Primary upper inner arterial branches (bold junction -> razor-sleek tips)
    left_upper = cubic_pts(sc(128, 136), sc(122, 102), sc(104, 72), sc(81, 49), steps=140)
    right_upper = cubic_pts(sc(128, 136), sc(134, 102), sc(152, 72), sc(175, 49), steps=140)
    stroke_tapered(vd, left_upper, 24.5 * s * small_boost, 6.4 * s * small_boost, c_main, c_tip)
    stroke_tapered(vd, right_upper, 24.5 * s * small_boost, 6.4 * s * small_boost, c_main, c_tip)

    emblem = Image.alpha_composite(halo_layer, vessels)

    # Luminous inner vascular highlight ridge (alpha-composited on its own layer for >= 32px)
    if target_size >= 32:
        ridge_layer = Image.new("RGBA", (dim, dim), (0, 0, 0, 0))
        rd = ImageDraw.Draw(ridge_layer)
        ridge_c0 = (255, 190, 198, 108)
        ridge_c1 = (255, 190, 198, 16)
        stroke_tapered(rd, cubic_pts(sc(128, 186), sc(128, 170), sc(128, 154), sc(128, 138), steps=50), 3.2 * s, 5.8 * s, ridge_c1, ridge_c0)
        stroke_tapered(rd, cubic_pts(sc(126, 128), sc(118, 100), sc(104, 78), sc(88, 59), steps=60), 4.0 * s, 1.4 * s, ridge_c0, ridge_c1)
        stroke_tapered(rd, cubic_pts(sc(130, 128), sc(138, 100), sc(152, 78), sc(168, 59), steps=60), 4.0 * s, 1.4 * s, ridge_c0, ridge_c1)
        emblem = Image.alpha_composite(emblem, ridge_layer)

    # Bright central pulse core node + crisp specular highlight
    core_layer = Image.new("RGBA", (dim, dim), (0, 0, 0, 0))
    cd = ImageDraw.Draw(core_layer)
    core_r = 16.5 * s * small_boost
    cd.ellipse((hx - core_r, hy - core_r, hx + core_r, hy + core_r), fill=(255, 64, 87, 255))
    inner_layer = Image.new("RGBA", (dim, dim), (0, 0, 0, 0))
    ind = ImageDraw.Draw(inner_layer)
    inner_r = 7.8 * s * small_boost
    ind.ellipse((hx - inner_r, hy - inner_r * 1.1, hx + inner_r, hy + inner_r * 0.88), fill=(255, 208, 214, 240))
    emblem = Image.alpha_composite(emblem, core_layer)
    emblem = Image.alpha_composite(emblem, inner_layer)

    combined = Image.alpha_composite(base, Image.composite(emblem, Image.new("RGBA", (dim, dim), (0, 0, 0, 0)), mask))
    # Premultiply alpha before LANCZOS downsample to eliminate dark edge fringes
    premul = combined.convert("RGBa")
    resized = premul.resize((target_size, target_size), Image.Resampling.LANCZOS)
    return resized.convert("RGBA")

def encode_dib_frame(img):
    w, h = img.size
    pixels = img.load()
    # BITMAPINFOHEADER (40 bytes): biHeight = h * 2 (XOR + AND mask)
    header = struct.pack(
        "<IIIHHIIIIII",
        40, w, h * 2, 1, 32, 0, w * h * 4, 0, 0, 0, 0,
    )
    xor_buf = bytearray(w * h * 4)
    idx = 0
    for y in range(h - 1, -1, -1):
        for x in range(w):
            r, g, b, a = pixels[x, y]
            xor_buf[idx] = b
            xor_buf[idx + 1] = g
            xor_buf[idx + 2] = r
            xor_buf[idx + 3] = a
            idx += 4
    and_stride = ((w + 31) // 32) * 4
    and_buf = bytes(and_stride * h)
    return header + bytes(xor_buf) + and_buf

def encode_png_frame(img):
    buf = io.BytesIO()
    img.save(buf, format="PNG", optimize=True)
    return buf.getvalue()

def write_ico(out_path):
    entries = []
    for sz in SIZES:
        img = render_master(sz)
        if sz >= 256:
            payload = encode_png_frame(img)
            fmt = "PNG"
        else:
            payload = encode_dib_frame(img)
            fmt = "DIB"
        entries.append((sz, payload, fmt))

    header = struct.pack("<HHH", 0, 1, len(entries))
    offset = 6 + 16 * len(entries)
    dir_bytes = bytearray()
    for sz, payload, _ in entries:
        dim_b = 0 if sz >= 256 else sz
        dir_bytes += struct.pack(
            "<BBBBHHII",
            dim_b, dim_b, 0, 0, 1, 32, len(payload), offset,
        )
        offset += len(payload)

    with open(out_path, "wb") as f:
        f.write(header)
        f.write(dir_bytes)
        for _, payload, _ in entries:
            f.write(payload)

    for sz, payload, fmt in entries:
        print(f"[build-icon] frame {sz}x{sz} {fmt} 32bpp ({len(payload)} bytes)")
    print(f"[build-icon] wrote {out_path} ({offset} bytes, {len(entries)} sizes)")

if __name__ == "__main__":
    write_ico(sys.argv[1])
'@

$pyCode | & python - $OutIco
if ($LASTEXITCODE -ne 0) {
    throw "Python Pillow icon build failed with exit code $LASTEXITCODE"
}

if ($CompileResource) {
    if (-not (Test-Path $RcPath)) { throw "Resource script not found: $RcPath" }
    if (-not (Test-Path $WindresPath)) { throw "windres.exe not found: $WindresPath" }
    $rcDir = Split-Path -Parent $RcPath
    if ([string]::IsNullOrWhiteSpace($ObjOut)) { $ObjOut = Join-Path $rcDir "artery_icon.o" }
    if ([string]::IsNullOrWhiteSpace($ResOut)) { $ResOut = Join-Path $rcDir "artery_icon.res" }
    & $WindresPath "-I" $rcDir $RcPath "-O" "coff" "-o" $ObjOut
    if ($LASTEXITCODE -ne 0) { throw "windres COFF build failed with exit $LASTEXITCODE" }
    & $WindresPath "-I" $rcDir $RcPath "-O" "res" "-o" $ResOut
    if ($LASTEXITCODE -ne 0) { throw "windres RES build failed with exit $LASTEXITCODE" }
    Write-Output "[build-icon] compiled $ObjOut and $ResOut"
}

if (-not [string]::IsNullOrWhiteSpace($EmbedExe)) {
    if (-not (Test-Path $EmbedExe)) { throw "Target executable not found: $EmbedExe" }
    $rcedit = Get-Command "rcedit-x64.exe", "rcedit.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($rcedit) {
        & $rcedit.Source $EmbedExe "--set-icon" $OutIco
        if ($LASTEXITCODE -ne 0) { throw "rcedit failed with exit $LASTEXITCODE" }
        Write-Output "[build-icon] embedded $OutIco into $EmbedExe via $($rcedit.Source)"
    } else {
        Write-Output "[build-icon] rcedit not installed; embed manually via:"
        Write-Output "  rcedit-x64.exe `"$EmbedExe`" --set-icon `"$OutIco`""
        Write-Output "  or link COFF resource: `"$WindresPath`" -I `"$brandDir`" `"$RcPath`" -O coff -o artery_icon.o"
    }
}
