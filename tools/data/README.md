# Geographic source

`ne_110m_land.geojson` is the Natural Earth 1:110m land layer, downloaded from
[natural-earth-vector](https://github.com/nvkelso/natural-earth-vector/blob/master/geojson/ne_110m_land.geojson).

- Downloaded: 2026-12-07.
- Source SHA-256: `9e0729ee253ca7d7a5c4ae9395fb1902264c5377c52e224d13dd85010e2835d9`.
- License: [public domain](https://www.naturalearthdata.com/about/terms-of-use/).
- Attribution: Made with Natural Earth.

Run `python tools/generate_earth.py` from the repository root to regenerate
`Globe/EarthData.h`. Python's standard library is sufficient. The checked-in
GeoJSON makes generation reproducible and offline. No download is performed by
the sketch or the simulator.

The generator tests a 20,000-point Fibonacci sphere against the land polygons,
including their holes. It keeps all land samples and one in seventeen ocean
samples. The result has 6,627 vertices (5,793 on land), each stored as three
signed 16-bit coordinates plus a surface category. The effective C++ structure
size, including padding, is eight bytes per vertex on the verified toolchains.

`ne_110m_coastline.geojson` is the corresponding
[Natural Earth coastline layer](https://github.com/nvkelso/natural-earth-vector/blob/master/geojson/ne_110m_coastline.geojson),
also public domain, downloaded on 2026-12-07.
Its SHA-256 is `851f581ff5ffb844deed8ae1a9ce22e3c4bb3d74fa342cadb5d8e39b41ae7c3c`.
The same generator creates `Globe/EarthLines.h`: 8,067 vertices in 151 paths,
including the coastlines and a generated 30° graticule. Angular subdivisions
limit segments to approximately 1.5° before quantization. The coastline source
keeps geographic edges separate from polygon closure seams.

This is a decorative, low-resolution globe, not a navigation map. Polar ice
color is a latitude-based artistic treatment, not measured sea-ice coverage.
