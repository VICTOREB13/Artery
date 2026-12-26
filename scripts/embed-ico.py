"""Embeds a multi-size .ico file into a Windows PE executable as RT_ICON / RT_GROUP_ICON.

Uses Win32 kernel32 BeginUpdateResourceW / UpdateResourceW / EndUpdateResourceW so no
external rcedit binary is required.
"""

import ctypes
import struct
import sys
from ctypes import wintypes

RT_ICON = 3
RT_GROUP_ICON = 14
LANG_NEUTRAL = 0

k32 = ctypes.WinDLL("kernel32", use_last_error=True)
k32.BeginUpdateResourceW.argtypes = [wintypes.LPCWSTR, wintypes.BOOL]
k32.BeginUpdateResourceW.restype = wintypes.HANDLE
k32.UpdateResourceW.argtypes = [
    wintypes.HANDLE,
    wintypes.LPCWSTR,
    wintypes.LPCWSTR,
    wintypes.WORD,
    ctypes.c_void_p,
    wintypes.DWORD,
]
k32.UpdateResourceW.restype = wintypes.BOOL
k32.EndUpdateResourceW.argtypes = [wintypes.HANDLE, wintypes.BOOL]
k32.EndUpdateResourceW.restype = wintypes.BOOL


def make_int_resource(res_id: int) -> wintypes.LPCWSTR:
    return ctypes.cast(res_id, wintypes.LPCWSTR)


def embed_ico(exe_path: str, ico_path: str) -> None:
    with open(ico_path, "rb") as f:
        data = f.read()
    reserved, ico_type, count = struct.unpack_from("<HHH", data, 0)
    if reserved != 0 or ico_type != 1 or count == 0:
        raise ValueError(f"Invalid .ico header in {ico_path}")

    group_buf = bytearray(struct.pack("<HHH", 0, 1, count))
    icons = []
    for i in range(count):
        base = 6 + i * 16
        w, h, color_cnt, rsv, planes, bpp, size, offset = struct.unpack_from(
            "<BBBBHHII", data, base
        )
        icon_id = i + 1
        frame = data[offset : offset + size]
        if len(frame) != size:
            raise ValueError(f"Truncated icon frame {i} in {ico_path}")
        icons.append((icon_id, frame))
        group_buf += struct.pack(
            "<BBBBHHIH", w, h, color_cnt, rsv, planes, bpp, size, icon_id
        )

    handle = k32.BeginUpdateResourceW(exe_path, False)
    if not handle:
        raise OSError(ctypes.get_last_error(), f"BeginUpdateResourceW failed for {exe_path}")

    ok = False
    try:
        for icon_id, frame in icons:
            buf = ctypes.create_string_buffer(frame, len(frame))
            if not k32.UpdateResourceW(
                handle,
                make_int_resource(RT_ICON),
                make_int_resource(icon_id),
                LANG_NEUTRAL,
                buf,
                len(frame),
            ):
                raise OSError(ctypes.get_last_error(), f"UpdateResourceW RT_ICON {icon_id} failed")
        gbuf = ctypes.create_string_buffer(bytes(group_buf), len(group_buf))
        if not k32.UpdateResourceW(
            handle,
            make_int_resource(RT_GROUP_ICON),
            make_int_resource(1),
            LANG_NEUTRAL,
            gbuf,
            len(group_buf),
        ):
            raise OSError(ctypes.get_last_error(), "UpdateResourceW RT_GROUP_ICON 1 failed")
        ok = True
    finally:
        if not k32.EndUpdateResourceW(handle, not ok):
            if ok:
                raise OSError(ctypes.get_last_error(), f"EndUpdateResourceW failed for {exe_path}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        print("Usage: python scripts/embed-ico.py <exe_path> <ico_path>", file=sys.stderr)
        sys.exit(2)
    embed_ico(sys.argv[1], sys.argv[2])
    print(f"[embed-ico] embedded {sys.argv[2]} into {sys.argv[1]}")
