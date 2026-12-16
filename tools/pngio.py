"""Minimal PNG writer/reader: python stdlib only (zlib + struct).

Only what this study needs: 8-bit RGB / RGBA, non-interlaced. Rows are written with
the "Up" filter, which is exact and compresses smooth gradients and flat bands well.
"""

import struct
import zlib

PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"


def _chunk(kind, data):
    return (
        struct.pack(">I", len(data))
        + kind
        + data
        + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    )


def write_png(path, width, height, rows, channels=3, level=9):
    """Write an 8-bit PNG. `rows` is an iterable of bytes of length width*channels."""
    if channels not in (3, 4):
        raise ValueError("channels must be 3 or 4")
    stride = width * channels
    raw = bytearray()
    prev = bytes(stride)
    n = 0
    for row in rows:
        row = bytes(row)
        if len(row) != stride:
            raise ValueError("row %d has %d bytes, expected %d" % (n, len(row), stride))
        if n == 0:
            raw += b"\x00" + row
        else:
            raw += b"\x02" + bytes((a - b) & 0xFF for a, b in zip(row, prev))
        prev = row
        n += 1
    if n != height:
        raise ValueError("got %d rows, expected %d" % (n, height))
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2 if channels == 3 else 6, 0, 0, 0)
    blob = (
        PNG_SIGNATURE
        + _chunk(b"IHDR", ihdr)
        + _chunk(b"IDAT", zlib.compress(bytes(raw), level))
        + _chunk(b"IEND", b"")
    )
    with open(path, "wb") as f:
        f.write(blob)
    return len(blob)


def read_png(path):
    """Decode an 8-bit RGB/RGBA non-interlaced PNG -> (width, height, channels, rows)."""
    with open(path, "rb") as f:
        data = f.read()
    if data[:8] != PNG_SIGNATURE:
        raise ValueError("%s: not a PNG" % path)
    pos = 8
    width = height = 0
    colour_type = 0
    idat = bytearray()
    while pos < len(data):
        (length,) = struct.unpack(">I", data[pos:pos + 4])
        kind = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            width, height, depth, colour_type, _comp, _filt, interlace = struct.unpack(
                ">IIBBBBB", body)
            if depth != 8 or interlace != 0 or colour_type not in (2, 6):
                raise ValueError("%s: only 8-bit RGB/RGBA non-interlaced is supported" % path)
        elif kind == b"IDAT":
            idat += body
        elif kind == b"IEND":
            break
    raw = zlib.decompress(bytes(idat))
    bpp = 4 if colour_type == 6 else 3
    stride = width * bpp
    rows = []
    prev = bytearray(stride)
    p = 0
    for _y in range(height):
        f_type = raw[p]
        p += 1
        cur = bytearray(raw[p:p + stride])
        p += stride
        if f_type == 1:  # Sub
            for i in range(bpp, stride):
                cur[i] = (cur[i] + cur[i - bpp]) & 0xFF
        elif f_type == 2:  # Up
            for i in range(stride):
                cur[i] = (cur[i] + prev[i]) & 0xFF
        elif f_type == 3:  # Average
            for i in range(stride):
                a = cur[i - bpp] if i >= bpp else 0
                cur[i] = (cur[i] + ((a + prev[i]) >> 1)) & 0xFF
        elif f_type == 4:  # Paeth
            for i in range(stride):
                a = cur[i - bpp] if i >= bpp else 0
                b = prev[i]
                c = prev[i - bpp] if i >= bpp else 0
                q = a + b - c
                pa, pb, pc = abs(q - a), abs(q - b), abs(q - c)
                pred = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                cur[i] = (cur[i] + pred) & 0xFF
        elif f_type != 0:
            raise ValueError("%s: bad row filter %d" % (path, f_type))
        rows.append(cur)
        prev = cur
    return width, height, bpp, rows
