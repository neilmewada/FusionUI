# Chart requirements

Goal: charts as good as [ImPlot](https://github.com/epezent/implot), with everything the
[Pulse mockup](Mockups/PulseFirstVersion.html) needs. Match ImPlot's core (lines, areas, bars, scatter, axes, zoom and
pan), not all of its plot types. Smooth, good-looking live charts are where Fusion can beat it.

## Version 1: what Pulse needs

### Drawing

- [ ] Smooth curve through the points that never goes above or below the real values
- [ ] Area fill under the curve, with a top-to-bottom gradient
- [ ] Two areas on one chart (everything, and the selected process), each with its own opacity
- [ ] Glow on the line. The mockup fakes it with five wider, see-through lines, so it doesn't need blend modes
- [ ] Fade-out at the left edge
- [ ] A glowing dot at the newest value
- [ ] Everything clipped to the plot area

### Axes

- [ ] Time axis showing the last 60 seconds
- [ ] Value axis: fixed (0 to 100%), or automatic with round limits that animate when they change
- [ ] Grid lines behind the data
- [ ] Labels on any side, with custom text ("8 GB", "60 s ago")
- [ ] Axes, grid and labels can all be hidden, for the small tiles and sparklines

### Live data

- [ ] One new value per second, but the chart slides smoothly between them
- [ ] Only the visible time range is drawn, and old values are dropped
- [ ] Pause, and "Back to live"

### Interaction

- [ ] Vertical line and dot that snap to the nearest sample
- [ ] Click or drag to pin a moment; the left and right arrow keys move it
- [ ] The same moment shown on several charts at once
- [ ] Signals for the hovered and pinned time, so the process list can follow

### Size

- [ ] Looks right while its size animates, from a tile to a large chart

## Version 2: as good as ImPlot

- [ ] **Series:** line, stairs, scatter with markers, bars (grouped, stacked, horizontal), area between two lines, endless
  lines for limits
- [ ] **Gaps:** missing values leave a hole in the line
- [ ] **Mouse:** drag to pan, wheel to zoom at the cursor, drag a box to zoom in, double-click to fit. Dragging or
  scrolling on an axis changes only that axis
- [ ] **Axis limits:** lock one end, limit the zoom, flip the direction
- [ ] **Scales:** linear, logarithmic, and real dates and times
- [ ] **More axes:** a second value axis, and linked axes between charts
- [ ] **Legend:** click to hide a series, hover to highlight it
- [ ] **Tooltip** with the values of every series
- [ ] **Colors** for new series come from the theme
- [ ] **Data:** `double` positions, because `f32` is too coarse for timestamps; reads the app's data without copying it

## Version 3: only when something needs it

- [ ] Heatmaps and colormaps
- [ ] Histograms
- [ ] Pie charts
- [ ] Error bars and stems
- [ ] Annotations
- [ ] Draggable lines and points
- [ ] Subplots
- [ ] Drag and drop

## Missing in the painter

- [ ] **Area fill** using thin strips, with a smooth edge. Also has to handle two lines that cross (version 2)
- [ ] **Alpha per point**, for the fade at the left edge. Could be stored in the vertices, on top of the gradient
- [ ] **Proper line joins.** Spiky data has very sharp corners, and today's joins will probably look uneven there (not
  tested yet)

## Speed targets

These are suggestions, not measured yet.

- [ ] Pulse's 10 or so live charts take under 1 ms of CPU time per frame in a release build
- [ ] A line with 1 million points stays smooth, by drawing only the lowest and highest value per pixel column. ImPlot's
  README promises tens to hundreds of thousands
- [ ] A live chart repaints only itself, not the widgets around it

## Build order

1. Area fill and alpha per point, in `CurvesDemo` (PaintingSamples)
2. Smooth curve
3. Chart widget with axes, grid and labels. Design the axes with zoom in mind, because that's hard to add later
4. Live sliding and animated limits
5. Hover, pin and linked charts. This finishes Pulse's charts
6. Line joins, pan and zoom, then the rest of version 2
