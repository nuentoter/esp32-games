# Cozy 16-bit visual direction (approved)

The user selected concept 1 of six art directions. The game should feel like a
warm illustrated 16-bit woodland fishing game, not a generic flat UI.

- Pixel grid: native 160×85, doubled without interpolation to 320×170.
- Palette: rich blue water/sky, deep green pines, golden grass accents,
  warm red/orange angler and cabin, cream text, navy HUD. Shift colors for
  dawn/dusk, night, storms, autumn and snow. Maintain contrast.
- Scene composition: foreground angler and irregular grassy bank at left,
  distant layered mountains, forest and water in the middle, bobber to the
  right. Keep the line and bite animation clear over the environment.
- Every water has a distinctive landmark or shoreline: Cedar Pond cabin
  and lily pads, Alder Brook bridge/current, Blackwater Fen reeds and fewer
  trees, Stonebend River pier/current, Tidal Cove cliffs/lighthouse, North
  Reach open water and sailboat.
- Motion: gently drifting clouds and reflected wave highlights, bobber and
  splash animation, animated rod during reeling, rain in wet weather.
- Fish art: color, body profile and markings distinguish species; these are
  gameplay sprites, not accurate biological illustrations.
- UI: small high-contrast cream-on-navy labels and cropped pixel panels,
  gold accent for rewards. Never trade away readable controls or bite cues.
- Memory: no bitmap assets required; use integer drawing and RGB565.
  Preserve the previous save structure and controls.

The concept sheet is a high-resolution artistic reference; the renderer is
an original compact implementation, not a direct screen capture of that art.
Further work can introduce sprite sheets and additional handcrafted tiles
without increasing the logical pixel grid.
