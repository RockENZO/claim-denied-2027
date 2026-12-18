#!/usr/bin/env python3
"""Bake Grab3D CC0 vehicle GLBs into Assets/Scenery: scripts/vehicles.py <folder with the glb files>.

Each vehicle becomes body, glass and wheel meshes that share one base map and one packed map
(red: paint mask, green: roughness, blue: metalness). Paint is stored as shading only, so the
game can respray it. Vehicles face -z, wheels on y = 0, length in metres as listed. Needs numpy and Pillow.
"""
import io, json, struct, sys
import numpy as np
from PIL import Image

SIZE, STRIP = 1024, 64
# name: source, length, width factor, centre of the kept part, rear cut
CARS = {
    "Pickup": ("1970s-pickup-truck", 4.95, .97, None), "SedanA": ("1970s-sedan", 4.80, 1.0, None),
    "SedanB": ("1980s-sedan", 4.45, 1.0, None), "Wagon": ("1980s-station-wagon", 4.65, 1.0, None),
    "Hatch": ("1980s-hatchback", 3.90, 1.0, None), "Taxi": ("1990s-taxi", 4.55, 1.0, None),
    "Van": ("1990s-delivery-van", 4.85, 1.0, None), "Cab": ("tow-truck", 1.95, 1.0, 1.28),
}


def load(path):
    raw = open(path, "rb").read()
    size = struct.unpack("<I", raw[12:16])[0]
    doc, blob = json.loads(raw[20:20 + size]), raw[28 + size:]

    def view(i):
        v = doc["bufferViews"][i]
        return blob[v.get("byteOffset", 0):][:v["byteLength"]]

    def read(i):
        a = doc["accessors"][i]
        kind = {5121: "u1", 5123: "<u2", 5125: "<u4", 5126: "<f4"}[a["componentType"]]
        n = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[a["type"]]
        return np.frombuffer(view(a["bufferView"])[a.get("byteOffset", 0):], kind, a["count"] * n).reshape(-1, n)

    def image(i):
        return Image.open(io.BytesIO(view(doc["images"][doc["textures"][i]["source"]]["bufferView"]))).convert("RGB")
    return doc, read, image


def bake(name, folder, out):
    source, length, wide, cut = CARS[name]
    doc, read, image = load(f"{folder}/{source}.glb")
    nodes = [n for n in doc["nodes"] if "mesh" in n]
    main = next(n for n in nodes if n["name"].endswith("_body"))
    pbr = doc["materials"][doc["meshes"][main["mesh"]]["primitives"][0]["material"]]["pbrMetallicRoughness"]
    base = np.asarray(image(pbr["baseColorTexture"]["index"]).resize((SIZE, SIZE), Image.LANCZOS)).astype(float) / 255
    rough = np.asarray(image(pbr["metallicRoughnessTexture"]["index"]).resize((SIZE, SIZE), Image.LANCZOS)).astype(float) / 255
    # The coat is the most common colour that is neither trim black nor grey.
    level = base.max(2)
    chroma = base / np.maximum(base.sum(2, keepdims=True), 1e-3)
    spread = base.max(2) - base.min(2)
    pick = (level > .55) & (spread > .06) & (rough[..., 2] < .3)
    bins, count = np.unique((base[pick] * 24).astype(int), axis=0, return_counts=True)
    coat = (bins[count.argmax()] + .5) / 24
    gap = np.abs(chroma - coat / coat.sum()).sum(2)
    mask = np.clip((.075 - gap) / .03, 0, 1) * np.clip((level - .3) / .15, 0, 1) * (rough[..., 2] < .3)
    if name == "Wagon":
        mask = np.clip((.030 - gap) / .012, 0, 1) * np.clip((level - .45) / .1, 0, 1) * (rough[..., 2] < .3)
    tone = np.clip(level / coat.max(), 0, 1.06)
    art = base * (1 - mask[..., None]) + (tone * .94)[..., None] * mask[..., None]
    # Pastel lamps: clear glass for butter yellow, deep red for coral.
    r, g, b = base[..., 0], base[..., 1], base[..., 2]
    butter = (mask < .3) & (r > .8) & (g > .6) & (b < .62) & (r - b > .3)
    coral = (mask < .3) & (r > .75) & (g < .55) & (b < .55)
    if name not in ("Taxi",):
        art[butter] = (.90, .90, .86)
    if name != "Cab":
        art[coral] = (.50, .02, .02)
    page = np.zeros((SIZE + STRIP, SIZE, 3)); page[:SIZE] = art
    packed = np.zeros_like(page); packed[:SIZE, :, 0] = mask; packed[:SIZE, :, 1:] = rough[..., 1:]
    swatch = {}

    def flat(material):
        if material not in swatch:
            m = doc["materials"][material]; p = m["pbrMetallicRoughness"]; label = m["name"]
            x = len(swatch) * 32; assert x + 32 <= SIZE
            swatch[material] = ((x + 16) / SIZE, (SIZE + 32) / (SIZE + STRIP))
            colour = np.array(p.get("baseColorFactor", [.02, .02, .022, 1])[:3]) ** (1 / 2.2)
            metal, dull = p.get("metallicFactor", 0 if "tire" not in label else 0), p.get("roughnessFactor", .6)
            painted = "paint" in label
            if "tire" in label: colour, metal, dull = np.array([.10, .10, .105]), 0, .92
            if "rim" in label or "hubcap" in label or "chrome" in label: colour, metal, dull = np.array([.74, .75, .77]), .9, .3
            if "white" in label and name == "Cab": colour, metal, dull = np.array([.62, .63, .64]), .8, .4
            if "butter" in label or "lens" in label or "glow" in label: colour = np.array([.90, .90, .86])
            if painted: colour = np.array([.94] * 3)
            page[SIZE:, x:x + 32] = colour; packed[SIZE:, x:x + 32] = (float(painted), dull, metal)
        return swatch[material]

    def gather(kind):
        verts, tris, total = [], [], 0
        for n in nodes:
            wheel, glass = "_wheel_fl" in n["name"], n["name"].endswith("_windows")
            if "_wheel_" in n["name"] and not wheel and "well" not in n["name"]: continue
            if kind != ("wheel" if wheel else "glass" if glass else "body"): continue
            if name == "Cab" and not wheel and not glass and not n["name"].endswith(("_body", "_headlights")): continue
            for p in doc["meshes"][n["mesh"]]["primitives"]:
                pos = read(p["attributes"]["POSITION"]).astype(float)
                nor, idx = read(p["attributes"]["NORMAL"]).astype(float), read(p["indices"]).reshape(-1, 3).astype(int)
                own = p["material"] == doc["meshes"][main["mesh"]]["primitives"][0]["material"]
                uv = read(p["attributes"]["TEXCOORD_0"]).astype(float) * (1, SIZE / (SIZE + STRIP)) if own or glass else np.tile(flat(p["material"]), (len(pos), 1))
                if not wheel: pos = pos + np.array(n.get("translation", [0, 0, 0]))
                if cut and not wheel:
                    idx = idx[pos[idx][:, :, 2].mean(1) > cut + main["translation"][2]]
                keep, idx = np.unique(idx, return_inverse=True)
                verts.append(np.hstack([pos[keep], nor[keep], uv[keep]])); tris.append(idx.reshape(-1, 3) + total); total += len(keep)
        return np.vstack(verts), np.vstack(tris)

    body, bt = gather("body"); glass, gt = gather("glass"); wheel, wt = gather("wheel")
    low, high = body[:, :3].min(0), body[:, :3].max(0)
    scale = length / (high[2] - low[2]); middle = (high[2] + low[2]) / 2
    for part, centred in ((body, True), (glass, True), (wheel, False)):
        if centred: part[:, 2] -= middle
        part[:, :3] *= (scale * wide, scale, scale)
        part[:, [0, 2]] *= -1; part[:, [3, 5]] *= -1
    # The left wheel of a +z model is the right wheel once it faces -z; keep its outside on +x.
    wheel[:, [0, 2]] *= -1; wheel[:, [3, 5]] *= -1
    for suffix, (v, t) in {"": (body, bt), "Glass": (glass, gt), "Wheel": (wheel, wt)}.items():
        with open(f"{out}/{name}{suffix}.mesh", "wb") as f:
            f.write(struct.pack("<II", len(v), t.size)); f.write(v.astype("<f4").tobytes()); f.write(t.astype("<u4").tobytes())
    for k, sheet in ((1, page), (2, packed)):
        Image.fromarray((np.clip(sheet, 0, 1) * 255 + .5).astype("uint8")).save(f"{out}/{name}{k}.jpg", quality=90, subsampling=0)
    hubs = [n["translation"] for n in nodes if "_wheel_" in n["name"] and "well" not in n["name"] and n["name"][-2:] in ("fl", "rl")]
    shell = body[np.abs(body[:, 1] - (low[1] + .35 * (high[1] - low[1])) * scale) < .12]
    print('    {@"%s",{%.3f,%.3f,%.3f},%.3f,%.3f,%.3f,%.3f},   // %d tris, shell half width %.3f, spans z %.2f..%.2f' % (
        name, (high[0]) * scale * wide, high[1] * scale, length / 2, wheel[:, 1].max(), abs(hubs[0][0]) * scale * wide,
        -(hubs[0][2] - middle) * scale, -(hubs[-1][2] - middle) * scale, len(bt) + len(gt) + 4 * len(wt), np.abs(shell[:, 0]).max(), body[:, 2].min(), body[:, 2].max()))


if __name__ == "__main__":
    for car in CARS:
        bake(car, sys.argv[1], "Assets/Scenery")
