# Aranea Weaver

Aranea Weaver turns text into animated spider-web drawings. A seed can produce an orb, a tent, a tangle, a funnel, or another of **30 procedural web forms**. Replay the weave at Normal or Turbo speed, experiment with the finished silk, inspect the web’s measurements, or export the canvas as a PNG.

[Watch Aranea Weaver in action](https://ostella.design/applications/aranea/)

![Aranea Weaver Studio with the Web physics panel beside a restored pink Cedar17 tent web](docs/images/aranea-physics.png)

*The `Cedar17` web after **Restore threads**, with Breeze and Humidity visible.*

## The math behind the webs

A hash of the text seed selects a repeatable recipe for the web. For an orb, the builder lays a frame and radial spokes, then a temporary spiral, followed by the capture spiral. Hub placement, ring spacing, and strand sag are parameters in the drawing. The **Web measurements** panel shows the selected form and its geometry. Its tension reading is a unitless value derived from the strand-sag parameter.

The construction sequence and shapes draw on observations of web-building behavior and mathematical treatments of orb-web geometry. [Orb construction by Zschokke and Vollrath](https://www.eje.cz/artkey/eje-199503-0002_Web_construction_patterns_in_a_range_of_orb-weaving_spiders_Araneae.php) · [Web structure by Eberhard](https://stri-apps.si.edu/docs/publications/pdfs/2014_ZJLS_mult_web_designs.pdf) · [Orb-web geometry by Dal Poggetto et al.](https://doi.org/10.1002/adts.202100282) · [Web builder source](sources/FERRUM/COMPLETE/aranea/src/web_builder.cpp)

![The Cedar17 seed with a magenta tent web and the expanded measurements panel](docs/images/aranea-web-measurements.png)

*The `Cedar17` tent-web recipe lists 32 radials and 51 rings.*

## Web physics

Open **Web physics** after weaving. **Breeze** bends individual strands, and **Humidity** relaxes the model’s prestress. Left-click silk to pluck it and watch the spider investigate. Right-click or Ctrl+click to snip a thread. The model redistributes tension to nearby strands within its 25% damage limit. The panel reports damage, and **Restore threads** repairs the current web. [Wind model](sources/FERRUM/COMPLETE/aranea/src/weaver_propagatio.h) · [Tension redistribution](sources/FERRUM/COMPLETE/aranea/src/weaver_resiliens.h)

![Aranea reports one cut and shows the active Restore threads button for the Cedar17 web](docs/images/aranea-thread-snip.png)

*Right-click a thread to cut it. The panel reports the cut and shows when the surrounding silk compensates.*

## Run on Windows

Get the unsigned `aranea.exe` from the [v0.1.8 Windows x64 preview](https://github.com/OstellaDesign/aranea-weaver/releases/tag/v0.1.8). Place it in a writable folder and open it. The studio draws the web with Qt's software renderer.

1. Press **1** or choose **Initialize Sequence** to open the studio.
2. Enter a seed and choose **Spin silk**, or press **Enter**. Choose **Normal** or **Turbo** to set the construction speed.
3. Choose **Export PNG** or press **Ctrl+E** to export the canvas at its display pixel density. Images are written to `data/exports/CANON/MATERIA/FORGE/ARANEA` beside the executable.

Source, dependency source, and SHA-256 checksums are attached to the release. See [build instructions](build.md) for rebuilding and running the geometry checks.

## Gradus identity

**RETICULUM · The Web.** Aranea belongs here because it builds a form from connections. Individual strands become spokes, loops, and a complete web. [Explore the Gradus identities](https://github.com/OstellaDesign#gradus-identities)

## About this project

I’m a graphic designer by trade, and I vibe-coded Aranea Weaver with AI assistance as a hobby. I made it to explore what a word can look like when it becomes a web. This is a preview, and constructive feedback and bug reports are welcome.

By **OstellaDesign**. First-party code is available under GPL-3.0-or-later. See the [license](LICENSE) and [third-party notices](third_party/index.md).
