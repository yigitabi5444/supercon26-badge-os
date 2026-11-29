# Clock Faces V.0.1

Clock Faces by evren.builds includes Digital, Analog, Monolith, Pixel Block,
Meridian, Dayline and Switchboard. Clock remains available as its own app.

- Open **Faces** with the top-left button. The left buttons browse. The
  top-right button uses **Change Style** to cycle the preview.
- Clock Faces opens fullscreen after two short black-and-white clears,
  including the launcher's clear. Tap any button to show the controls,
  which hide after 30 seconds of inactivity. Hold both top buttons to go Home.
- Use the bottom-right **Select** button to save the face and go fullscreen.
- **Clear and Sync** sets the time over Wi-Fi, then runs one short
  black-and-white clear and redraws the fullscreen clock.
- Dayline blinks one LED on the hour in its Paper and Inverse modes.
  Quiet keeps the bar and silences the LED.

## Custom faces

In App Manager, install or update **Custom Clock Faces**. Open Clock Faces
again and choose **Faces**. The new faces appear after the built-ins.

Copy the [custom-day example](../app_manager/examples/clock_faces.json).
Give your face a stable `custom-` ID and credit its authors. For a **Minute
Marker** variant, keep a large local time and replace the day bar with an
hour progress bar. Draw on a 960 × 672 canvas and check that the result
stays legible in the smaller preview, in both Paper and Inverse. Each pack
holds up to four faces with 32 drawing commands per face.

Run the [pack tool](../app_manager/tools/pack_clock_faces.py) from the repo root.

```sh
python3 apps/app_manager/tools/pack_clock_faces.py my-faces.json --output OUT
```

Share your JSON, `payload.bin` and `unsigned-manifest.json` with the App
Manager channel maintainer for validation and signing. Keep the same face
ID across updates so the badge remembers the selection.

## Built-in type

The built-in faces use compact one-bit glyph subsets of [Archivo Black](https://github.com/google/fonts/tree/main/ofl/archivoblack),
[IBM Plex Mono Medium](https://github.com/google/fonts/tree/main/ofl/ibmplexmono) and
[Instrument Serif](https://github.com/google/fonts/tree/main/ofl/instrumentserif).
The [font notices](licenses) apply to the generated spans. Run the generator
on macOS with the three original TTFs to regenerate `clock_fonts.inc`.

```sh
swift apps/clock_faces/tools/make_clock_fonts.swift   ArchivoBlack-Regular.ttf IBMPlexMono-Medium.ttf InstrumentSerif-Regular.ttf   > apps/clock_faces/clock_fonts.inc
```
