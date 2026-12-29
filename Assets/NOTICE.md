Runner.glb is the rigged download of [Man in T-Shirt and Jeans](https://grab3d.com/models/characters/man-in-t-shirt/) by Grab3D, [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). The file includes its own provenance under Armature extras. The macOS preview uses the run take for swing-foot orientation, custom upper-body posing and physical joint targets.

SHA-256 fd28741177f5dda9942aa444b3035d11d07d80f7b70044445ececb1586d98d5f

## Cast

Scenery/Elder.mesh and Scenery/Elder.jpg are derived from [Elderly Woman](https://grab3d.com/models/characters/elderly-woman/) by Grab3D, [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/), downloaded 2026-12-28. The model is an AI-assisted character, not a scan of a person. The full GLB (SHA-256 `00a902fa23ea9570f9ea1c06e0ee9ee3640f0e106f80029f47c2ced5897990b3`) is excluded. `scripts/elder.py` crops and reduces the head and neck, adjusts their fit, masks unused UV islands and measures six cardigan cross sections. Mac/Elder.h reshapes that head at load time for each neighbour (hair, headscarf, wrinkles, an opened mouth and expressions) without any further download. Lady.h fits those sections to the shared Runner body with its original hands, waistband and shoes.

Cast/Kit.glb is the rigged download of [Hiker](https://grab3d.com/models/characters/hiker/) by Grab3D, [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/), downloaded 2026-12-18 and bundled unmodified. It shares the Runner rig layout (24 joints, 52-byte interleaved vertices). At load time each vertex is moved by its skin-weighted joint offsets so the scan binds to the Runner skeleton. Kit Fox uses it; Show/Kit*.png are fallback stills rendered from it by this game.

SHA-256 1235034c1d7224aeba9a51fe528bf80a19cd37ba67a8897a4a07d8781b96fbb1

Cast/Sam.glb is the rigged [Boxer](https://grab3d.com/models/characters/boxer/) and Cast/Vic.glb the rigged [Fisherman](https://grab3d.com/models/characters/fisherman/), both by Grab3D, CC0 1.0, downloaded 2026-12-18, bundled unmodified and retargeted the same way. Show/Sam*.png and Show/Vic*.png are fallback stills rendered from them.

SHA-256 Sam.glb e47874914751aa063705a7c8666b38ff6b403eb6636a77cba6c199132301555b
SHA-256 Vic.glb 3986f102ad6828cd1b54c24cfda640dbab4b55d577f2c13eb4967bf8830b387a

## Rooftop environment

[Poly Haven CC0](https://polyhaven.com/license) assets bundled for offline play.

- Sky.jpg — [Sunset JHB Central](https://polyhaven.com/a/sunset_jhbcentral), tone-mapped panorama resized to 6144 × 3072.
- Slab.jpg, Normal.jpg, Rough.jpg — [Concrete Floor Worn 001](https://polyhaven.com/a/concrete_floor_worn_001), 2K diffuse, 1K OpenGL normal and roughness.
- Brick.jpg — [Brick Wall 005](https://polyhaven.com/a/brick_wall_005), 1K diffuse.

## Canyon events

Poly Haven CC0 materials. The original files were verified against the Poly Haven file metadata before resizing the panorama.

- [Valley of Desolation](https://polyhaven.com/a/valley_of_desolation) — Desert.jpg, tone-mapped sky resized to 4096 pixels wide.
- [Dry Ground Rocks](https://polyhaven.com/a/dry_ground_rocks) and [Sandstone Cracks](https://polyhaven.com/a/sandstone_cracks) — 2K diffuse and 1K OpenGL normal maps.
- Assets/Show contains selection thumbnails rendered by this game. The X-ray diagram is drawn at runtime. No frames or sounds from the reference video are bundled.

## Scenery

The offline meshes and JPEG maps in Scenery are derived from CC0 assets.

- Grab3D — [Shopping Cart](https://grab3d.com/models/props/shopping-cart/). Converted to indexed position, normal and UV buffers. Cart wheels use a separate mesh. The numbered maps contain normals, base color and packed roughness/metallic data respectively.
- Poly Haven — [Tree Small 02](https://polyhaven.com/a/tree_small_02), [Wild Rooibos Bush](https://polyhaven.com/a/wild_rooibos_bush), [Rock Face 01](https://polyhaven.com/a/rock_face_01), [Namaqualand Boulder 03](https://polyhaven.com/a/namaqualand_boulder_03) and [Asphalt 02](https://polyhaven.com/a/asphalt_02). Reduced geometry, sampled foliage cards and 1K maps for real-time use.
- Scenery/woods_diff.jpg and Scenery/woods_mask.jpg are pictures of a row of trees rendered by this project (`--golf wood`) from the same CC0 Tree Small 02 mesh and maps.

### Vehicles

Grab3D models under [CC0 1.0](https://grab3d.com/license/), downloaded 2026-12-18. `scripts/vehicles.py` scales them, splits body, glass and wheels, packs a paint mask with roughness and metalness, and keeps the paint as shading so the game can respray it. Only the front of the tow truck is used, as the cab of the flatbeds. Plates and drivers are made by the game.

| Asset | Source | SHA-256 of the original GLB |
| --- | --- | --- |
| Pickup | [1990s-pickup-truck](https://grab3d.com/models/vehicles/1990s-pickup-truck/) (downloaded 2026-12-21, replaces the 1970s pickup) | `6717acf895b3f47657eb92962c452ebe8ad08f066d7849c32cc6a506ed68ee79` |
| SedanA | [1990s-sedan](https://grab3d.com/models/vehicles/1990s-sedan/) (downloaded 2026-12-21, replaces the 1970s sedan) | `91e8486ffbe598da286439b9dabefbd6663a1fc33f7cc9c247b316534b5ef4b5` |
| SedanB | [1980s-sedan](https://grab3d.com/models/vehicles/1980s-sedan/) | `3c68f031d3d6833aa8c8b6bcceb636b4d7f18842815c2043a2bc1f44d7753a44` |
| Wagon | [1980s-station-wagon](https://grab3d.com/models/vehicles/1980s-station-wagon/) | `4feeeb8eaf21855f52a5977e888cd265dc3e561f2426c1460ce7a45fa4511fd5` |
| Hatch | [1980s-hatchback](https://grab3d.com/models/vehicles/1980s-hatchback/) | `59447d7f98e191efe367e20d68285e4085b9e1c6880c622e06a535f13c09cae4` |
| Taxi | [1990s-taxi](https://grab3d.com/models/vehicles/1990s-taxi/) | `0e7735285c043ebb84f509f2574cb5a1dd855ed3e651a6cd7f2ad5e015b713f1` |
| Van | [1990s-delivery-van](https://grab3d.com/models/vehicles/1990s-delivery-van/) | `7dca6bd72ff67fb2fa044ae101d02e0897b7ea19fcf0a42372d9a23533b461c9` |
| Cab | [tow-truck](https://grab3d.com/models/vehicles/tow-truck/) | `bba44fccdf42e4f6805d6f17209112b3256448d38e3afbd674c41cd8b0bc934d` |

## Simulated radiographs

Show/Films.png is an original AI-generated game texture atlas. The HUD selects seven views for eleven simulated contact points and mirrors limb views by side. These illustrations do not contain patient data or model injury severity.

Show/Golf.jpg and the root Golf.jpg are native game captures from Parole in One. The course, insurance stamps, vehicle, flags and breakable signs are original procedural geometry. The course reuses the existing performer scans, tree_small_02, rooftop normal texture, grass and sky. No reference video frames are shipped.
