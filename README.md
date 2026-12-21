<a href="https://github.com/OstellaDesign/OstellaDesign/blob/main/gradus/reticulum.md"><img src="https://raw.githubusercontent.com/OstellaDesign/OstellaDesign/main/assets/gradus/reticulum.png" width="72" height="72" alt="RETICULUM · The Web" align="right"></a>

# ARANEA WEAVER

Aranea Weaver turns text into animated spider-web drawings. A seed can produce an orb, a tent, a tangle, a funnel, or another of **30 procedural web forms**. Replay the weave at Normal or Turbo speed, experiment with the finished silk, inspect the web’s measurements, or export the canvas as a PNG.

**[Download Aranea Weaver for Windows x64](https://github.com/OstellaDesign/aranea-weaver/releases/latest/download/aranea.exe)** · [Release notes, source, and checksums](https://github.com/OstellaDesign/aranea-weaver/releases/latest)

[Watch Aranea Weaver in action](https://ostella.design/applications/aranea/)

![Aranea Weaver Studio with the Web physics panel beside a restored pink Cedar17 tent web](docs/images/aranea-physics.png)

*The `Cedar17` web after **Restore threads**, with Breeze and Humidity visible.*

## Run on Windows

Save `aranea.exe` in a writable folder and open it. Press **1** or choose **Initialize Sequence** to open the studio. Aranea Weaver draws the web with Qt’s software renderer.

The executable is unsigned. To check your download, run `Get-FileHash .\aranea.exe -Algorithm SHA256` in PowerShell from the download folder and compare the result with [SHA256SUMS.txt](https://github.com/OstellaDesign/aranea-weaver/releases/latest/download/SHA256SUMS.txt).

1. Enter a seed and choose **Spin silk**, or press **Enter**. Choose **Normal** or **Turbo** to set the construction speed.
2. Choose **Export PNG** or press **Ctrl+E** to export the canvas at its display pixel density. Find exported images in `data/exports/CANON/MATERIA/FORGE/ARANEA` beside the executable.

## The math behind the webs

A hash of the text seed selects a repeatable recipe for the web. For an orb, the builder lays a frame and radial spokes, then a temporary spiral, followed by the capture spiral. Hub placement, ring spacing, and strand sag are parameters in the drawing. The **Web measurements** panel shows the selected form and its geometry. Its tension reading is a unitless value derived from the strand-sag parameter.

The construction sequence and shapes draw on observations of web-building behavior and mathematical treatments of orb-web geometry. [Orb construction by Zschokke and Vollrath](https://www.eje.cz/artkey/eje-199503-0002_Web_construction_patterns_in_a_range_of_orb-weaving_spiders_Araneae.php) · [Web structure by Eberhard](https://stri-apps.si.edu/docs/publications/pdfs/2014_ZJLS_mult_web_designs.pdf) · [Orb-web geometry by Dal Poggetto et al.](https://doi.org/10.1002/adts.202100282) · [Web builder source](sources/FERRUM/COMPLETE/aranea/src/web_builder.cpp)

![The Cedar17 seed with a magenta tent web and the expanded measurements panel](docs/images/aranea-web-measurements.png)

*The `Cedar17` tent-web recipe lists 32 radials and 51 rings.*

## Web physics

Open **Web physics** after weaving. **Breeze** bends individual strands, and **Humidity** relaxes the model’s prestress. Left-click silk to pluck it and watch the spider investigate. Right-click or Ctrl+click to snip a thread. The model redistributes tension to nearby strands within its 25% damage limit. The panel reports damage, and **Restore threads** repairs the current web. [Wind model](sources/FERRUM/COMPLETE/aranea/src/weaver_propagatio.h) · [Tension redistribution](sources/FERRUM/COMPLETE/aranea/src/weaver_resiliens.h)

![Aranea reports one cut and shows the active Restore threads button for the Cedar17 web](docs/images/aranea-thread-snip.png)

*Right-click a thread to cut it. The panel reports the cut and shows when the surrounding silk compensates.*

## Build from source

See the [Windows build guide](build.md) for dependencies, compilation, and tests.

## Gradus identity

**[RETICULUM](https://github.com/OstellaDesign/OstellaDesign/blob/main/gradus/reticulum.md) · The Web.** Individual strands become spokes, loops, and a complete web.

## About this project

I’m a graphic designer who builds software as a hobby with AI assistance. Try it on your own setup before relying on it for important work. Bug reports and constructive feedback are welcome.

Made by **OstellaDesign**. First-party code is available under [GPL-3.0-or-later](LICENSE). [Third-party notices](third_party/index.md)
