"""Bake Grab3D Elderly Woman (full GLB) for the existing SceneKit skeleton.
Usage: python scripts/elder.py path/to/elderly-woman.glb
Requires trimesh 5.2.6, numpy, scipy, Pillow. Never package the input.
"""
import sys
import struct
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter
import trimesh
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components

asset = Path("Assets/Scenery/Elder")
mesh = trimesh.load(sys.argv[1], force="mesh")
if len(mesh.faces) != 800000:
    raise ValueError("Expected the full 800k triangle Elderly Woman mesh")
v = np.array(mesh.vertices)
x, y, z = v.T
# Cross sections of the cardigan, excluding sleeves. Used to tailor the
# existing knitted shirt without changing the stick hand or skirt anchors.
for level in (.93, .99, 1.05, 1.11, 1.17, 1.23):
    band = v[(abs(y-level)<.005) & (abs(x)<.20)]
    print(level, np.percentile(band[:, [0, 2]], [2, 98], axis=0).round(3))

# Keep neck through bun. Narrow the collar into the neckline of the jumper.
faces = mesh.faces[(y[mesh.faces] > 1.255).all(axis=1)]
used, tri = np.unique(faces.flatten(), return_inverse=True)
tri = tri.reshape(-1, 3)
points = v[used].copy()
uv = np.array(mesh.visual.uv[used])
normals = np.array(mesh.vertex_normals[used])
x, y, z = points.T
# Preserve the neck overlap while lifting the jaw above the sweater.
# Chin and neck share height, but only the back of the throat should stretch.
lift = np.maximum(np.clip((y-1.255)/.035, 0, 1), np.clip((z-.009)/.021, 0, 1))
# Tuck the original coat collar inside the jumper neckline.
collar = np.clip((1.303-y)/.026,0,1)*np.clip((.023-z)/.014,0,1)
x *= .86*(1-.30*collar)
z[:] = z + (-.055-z)*.4*collar
z[:] = z*.86 + .004
y[:] = 1.421 + .082*lift + (y-1.255)*.91 - np.maximum(y-1.48, 0)*.35
# Cluster in 3D, preserving finer eyelids, lips and brows. Average positions
# across seams, but only merge UVs within the same texture island.
step = np.where((z>0) & (y<1.65), .002, .004)
_, group = np.unique(np.c_[np.rint(points/step[:, None]), step], axis=0, return_inverse=True)


def mean(data, ids):
    return np.stack([np.bincount(ids, c) for c in data.T], axis=1)/np.bincount(ids)[:, None]

a, b = tri.flatten(), np.roll(tri, 1, axis=1).flatten()
graph = coo_matrix((np.ones(len(a)), (a, b)), shape=(len(used),)*2)
_, island = connected_components(graph, directed=False)
_, sample, ids = np.unique(np.c_[group, island], axis=0, return_inverse=True, return_index=True)
points = mean(points, group)[group[sample]]
normals = mean(normals, ids)
normals /= np.maximum(np.linalg.norm(normals, axis=1, keepdims=True), 1e-7)
uv = mean(uv, ids)
uv[:, 1] = 1 - uv[:, 1]
tri = ids[tri]
tri = tri[(np.diff(np.sort(tri, axis=1), axis=1)>0).all(axis=1)]
with asset.with_suffix(".mesh").open("wb") as f:
    f.write(struct.pack("<II", len(points), tri.size))
    np.c_[points, normals, uv].astype("<f4").tofile(f)
    tri.astype("<u4").tofile(f)
# Ship only the UV islands used by the head, with a gutter for mipmaps.
size = 2048
atlas = mesh.visual.material.baseColorTexture.resize((size, size), Image.Resampling.LANCZOS)
mask = Image.new("L", atlas.size)
draw = ImageDraw.Draw(mask)
for polygon in (uv[tri]*size).astype(int):
    draw.polygon(polygon.flatten().tolist(), fill=255)
mask = mask.filter(ImageFilter.MaxFilter(13))
atlas.paste((116, 98, 85), (0, 0, size, size), Image.eval(mask, lambda x: 255-x))
# The original white blouse peeks over the new neckline. Continue the
# shaded skin of the throat across the cropped edge instead.
throat = Image.new("L", atlas.size)
paint = ImageDraw.Draw(throat)
low = (points[:, 1] < 1.55) & (points[:, 2] < .026)
for polygon in (uv[tri[low[tri].any(axis=1)]]*size).astype(int):
    paint.polygon(polygon.flatten().tolist(), fill=255)
atlas.paste((177, 125, 100), (0, 0, size, size), throat.filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.GaussianBlur(1)))
atlas.save(asset.with_suffix(".jpg"), quality=94)
print(len(points), len(tri))
