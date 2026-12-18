# Aranea Weaver

Aranea Weaver turns text into animated spider-web drawings. A seed can produce an orb, a tent, a tangle, a funnel, or another of **30 procedural web forms**. Replay the same geometry at Normal or Turbo speed, inspect the web’s measurements, or export the silk as a PNG.

![Aranea Weaver Studio with seed controls beside a violet orb web](docs/images/aranea-default.png)

*The `ARMISTICE` seed builds a violet orb in Normal mode.*

## The math behind the webs

A hash of the text seed selects a repeatable recipe for the web. For an orb, the builder lays a frame and radial spokes, then a temporary spiral, followed by the capture spiral. Hub placement, ring spacing, and strand sag are parameters in the drawing. The **Web measurements** panel shows the selected form and its geometry. Its tension reading is a unitless value derived from the strand-sag parameter.

The construction sequence and shapes draw on observations of web-building behavior and mathematical treatments of orb-web geometry. [Orb construction by Zschokke and Vollrath](https://www.eje.cz/artkey/eje-199503-0002_Web_construction_patterns_in_a_range_of_orb-weaving_spiders_Araneae.php) · [Web structure by Eberhard](https://stri-apps.si.edu/docs/publications/pdfs/2014_ZJLS_mult_web_designs.pdf) · [Orb-web geometry by Dal Poggetto et al.](https://doi.org/10.1002/adts.202100282) · [Web builder source](sources/FERRUM/COMPLETE/aranea/src/web_builder.cpp)

![The Cedar17 seed with a magenta tent web and the expanded measurements panel](docs/images/aranea-web-measurements.png)

*The `Cedar17` tent-web recipe lists 32 radials and 51 rings.*

## Run on Windows

Get the unsigned `aranea.exe` from the [v0.1.0 Windows x64 preview](https://github.com/OstellaDesign/aranea-weaver/releases/tag/v0.1.0). Place it in a writable folder and open it. The studio draws the web with Qt's software renderer.

1. Press **1** or choose **Initialize Sequence** to open the studio.
2. Enter a seed and choose **Spin silk**, or press **Enter**. Choose **Normal** or **Turbo** to set the construction speed.
3. Choose **Save silk PNG** to export the canvas at its display pixel density. Images are written to `data/exports/CANON/MATERIA/FORGE/ARANEA` beside the executable.

Source, dependency source, and SHA-256 checksums are attached to the release. See [build instructions](build.md) for rebuilding and running the geometry checks.

## Gradus identity

**RETICULUM · The Web.** Aranea belongs here because it builds a form from connections. Individual strands become spokes, loops, and a complete web. [Explore the Gradus identities](https://github.com/OstellaDesign#gradus-identities)

## About this project

I’m a graphic designer by trade, and I vibe-coded Aranea Weaver with AI assistance as a hobby. I made it to explore what a word can look like when it becomes a web. This is a preview, and constructive feedback and bug reports are welcome.

By **OstellaDesign**. First-party code is available under GPL-3.0-or-later. See the [license](LICENSE) and [third-party notices](third_party/index.md).
