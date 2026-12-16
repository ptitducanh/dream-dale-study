"""glTF 2.0 writer for the study's generated meshes (positions/normals/uvs/index buffer +
one PNG base-colour texture). Files go to disk as <name>.gltf + <name>.bin + <png>."""

import array
import json
import os
import sys


def _f32(values):
    a = array.array("f", values)
    if sys.byteorder == "big":
        a.byteswap()
    return a


def _u32(values):
    a = array.array("I", values)
    if a.itemsize != 4:
        import struct
        return struct.pack("<%dI" % len(values), *values)
    if sys.byteorder == "big":
        a.byteswap()
    return a


def write_mesh_gltf(gltf_path, mesh_name, positions, normals, uvs, indices,
                    image_uri, material_name="surface", roughness=1.0, metallic=0.0):
    """Write <gltf_path> + its .bin next to it. Returns (gltf_bytes, bin_bytes)."""
    vert_count = len(positions) // 3
    if len(normals) != len(positions) or len(uvs) != 2 * vert_count:
        raise ValueError("attribute counts disagree")
    if not indices or len(indices) % 3:
        raise ValueError("mesh has no triangles")
    if max(indices) >= vert_count:
        raise ValueError("index out of range")

    pos = _f32(positions)
    nrm = _f32(normals)
    tex = _f32(uvs)
    idx = _u32(indices)

    pos_bytes = bytes(pos)
    nrm_bytes = bytes(nrm)
    tex_bytes = bytes(tex)
    idx_bytes = bytes(idx)

    blob = bytearray()
    views = []

    def add_view(data, target):
        while len(blob) % 4:
            blob.append(0)
        offset = len(blob)
        blob.extend(data)
        view = {"buffer": 0, "byteOffset": offset, "byteLength": len(data)}
        if target is not None:
            view["target"] = target
        views.append(view)
        return len(views) - 1

    v_indices = add_view(idx_bytes, 34963)
    v_pos = add_view(pos_bytes, 34962)
    v_nrm = add_view(nrm_bytes, 34962)
    v_uv = add_view(tex_bytes, 34962)

    # min/max must describe the stored float32 values exactly.
    minx = miny = minz = float("inf")
    maxx = maxy = maxz = float("-inf")
    for i in range(0, len(pos), 3):
        x, y, z = pos[i], pos[i + 1], pos[i + 2]
        if x < minx:
            minx = x
        if x > maxx:
            maxx = x
        if y < miny:
            miny = y
        if y > maxy:
            maxy = y
        if z < minz:
            minz = z
        if z > maxz:
            maxz = z

    doc = {
        "asset": {"generator": "legend-of-zelda-study/tools/gltfio.py", "version": "2.0"},
        "scene": 0,
        "scenes": [{"name": mesh_name, "nodes": [0]}],
        "nodes": [{"mesh": 0, "name": mesh_name}],
        "meshes": [{
            "name": mesh_name,
            "primitives": [{
                "attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2},
                "indices": 3,
                "material": 0,
                "mode": 4,
            }],
        }],
        "materials": [{
            "name": material_name,
            "pbrMetallicRoughness": {
                "baseColorTexture": {"index": 0},
                "metallicFactor": metallic,
                "roughnessFactor": roughness,
            },
        }],
        "textures": [{"sampler": 0, "source": 0}],
        "images": [{"mimeType": "image/png", "uri": image_uri}],
        "samplers": [{"magFilter": 9729, "minFilter": 9987, "wrapS": 10497, "wrapT": 10497}],
        "accessors": [
            {"bufferView": v_pos, "componentType": 5126, "count": vert_count, "type": "VEC3",
             "min": [minx, miny, minz], "max": [maxx, maxy, maxz]},
            {"bufferView": v_nrm, "componentType": 5126, "count": vert_count, "type": "VEC3"},
            {"bufferView": v_uv, "componentType": 5126, "count": vert_count, "type": "VEC2"},
            {"bufferView": v_indices, "componentType": 5125, "count": len(indices), "type": "SCALAR"},
        ],
        "bufferViews": views,
        "buffers": [{"byteLength": len(blob), "uri": os.path.basename(gltf_path)[:-5] + ".bin"}],
    }

    bin_path = os.path.splitext(gltf_path)[0] + ".bin"
    with open(bin_path, "wb") as f:
        f.write(bytes(blob))
    text = json.dumps(doc, indent=1) + "\n"
    with open(gltf_path, "w") as f:
        f.write(text)
    return len(text), len(blob), vert_count, len(indices) // 3
