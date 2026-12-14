# PixelForge Studio (C++17 + Dear ImGui + DirectX 11)

**PixelForge** is a native C++ desktop non-destructive photo & filter studio built to solve a real software engineering problem: **composing, reordering, enhancing, previewing, and exporting raster images in real time without tight coupling or class explosion.**

---

## Design Patterns Used (and Why Each One Is Needed)

| Pattern | Problem Solved | Key Classes | Source Files |
| :--- | :--- | :--- | :--- |
| **1. Decorator** | Applying multiple filters in arbitrary orders (`Grayscale -> Blur -> Vignette -> Frame`) would require combinatorial subclasses without dynamic wrapping. | `IImageSource`, `BaseImageSource`, `ImageFilterDecorator`, `ConcreteFilters` (10 filters) | `src/patterns/decorator/` |
| **2. Factory** | Keeps UI menus and presets decoupled from concrete filter and strategy classes; adding a new filter only registers metadata in one place. | `FilterFactory`, `StrategyFactory` | `src/patterns/factory/` |
| **3. Strategy** | Swaps post-processing enhancement algorithms (`None`, `Auto-Levels`, `Sharpen`, `Sobel Edge`) and file export formats (`PNG`, `BMP`, `PPM`, `ASCII Art`) at runtime with zero `if/else` chains. | `IEnhancementStrategy`, `IExportStrategy`, concrete strategies | `src/patterns/strategy/` |
| **4. Observer** | Keeps the core `ImageDocument` domain model 100% independent of DirectX 11, Dear ImGui, and analytics panels while keeping all UI views synchronized automatically. | `ImageDocument` (Subject), `IDocumentObserver`, `CanvasTextureObserver`, `HistogramObserver`, `ActivityLogObserver` | `src/patterns/observer/` & `src/ui/` |

---

## Features

- **Real-Time Non-Destructive Filter Stack**: Stack up to 10 filters (`Grayscale`, `Sepia`, `Brightness`, `Contrast`, `Invert`, `Box Blur`, `Vignette`, `Pixelate`, `Frame Border`, `Watermark`), toggle layers on/off, adjust parameters live, and reorder layers (`^`/`v`) to see order sensitivity.
- **Built-in Scenes + Local Image Loading**: Launches ready-to-demo with 3 procedural scenes (`Sunset Landscape`, `Studio Color Chart`, `Neon City Grid`) and supports loading `.png`, `.jpg`, `.bmp` files from disk.
- **Compare Modes**: Switch between `Processed`, draggable `Split Wipe`, and `Side-by-Side` original vs. processed comparison.
- **Live Observers**: DirectX 11 GPU texture viewport, 256-bin layered RGB/Luminance histogram, and timestamped Event Log update automatically on every edit.
- **Pattern Inspector Modal**: Click **Pattern Inspector** in the top toolbar during a presentation to display the live runtime Decorator chain, Factory catalog, active Strategies, and Observer notification counts.

---

## Building & Running (Windows + MSVC 2022)

```bat
cd PixelForge
build.bat
```

This compiles:
- `PixelForge\build\PixelForge.exe` — Native DirectX 11 + Dear ImGui studio app
- `PixelForge\build\PixelForgeTests.exe` — Automated unit tests covering all 4 patterns

Run the tests:
```bat
PixelForge\build\PixelForgeTests.exe
```

Launch the studio UI:
```bat
PixelForge\build\PixelForge.exe
```
