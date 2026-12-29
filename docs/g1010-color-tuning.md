# G1010 Plain V1 (experimental)

Target: Canon PIXMA G1010, plain paper, 600 dpi. The original driver printed
color and especially gray midtones much darker than the Canon Windows driver.
The remap is based on an approximate match of the two printed A4 ramp charts
from a single comparison photograph, not spectrophotometer or ICC data.

The four per-ink curves remap nominal CMYK demand before the existing dot-gain
correction. The GCR, dither, BJL framing and printer test page are unchanged.
The profile applies only to the G1000 stream model (currently used only by
the G1010) at 600 dpi. 300 dpi and other printer models retain original tones.
It affects ordinary RGB/gray print jobs including IPP and Web UI uploads.
Solid K is preserved for text; the last 10 percent of the K curve is steep as
a result and shadow gradation needs checking on actual paper. Mixed colors
are not independently profiled yet.

On ESP32-S3 N16R8, build the experimental firmware or rollback respectively:

    pio run -e esp32s3
    pio run -e esp32s3-g1010-original

The second build uses G1010_COLOR_PROFILE=0; all other settings are inherited.
Firmware/rollback builds and QEMU must be verified before uploading either
image to the board. No flash or OTA is part of this change.

After successful firmware verification, compare the same WP01 chart at A4,
600 dpi, plain paper, standard quality and the same scale, using the Canon
driver, Original, and Plain V1. Print the PDF as an ordinary job (not the
board's built-in test page, which bypasses the RGB renderer). Inspect gray
steps, skin tones, bright primaries, shadow detail and solid black text.
Photograph the dry pages together under identical illumination. Adjust the
curve only after the next real print; V1 is not a color accuracy guarantee.

Native focused check:

    make -C host bjl_color_test bjl_color_test_original
    host/bjl_color_test
    host/bjl_color_test_original

Then run the project gates (AGENTS.md), including Gutenprint/AirPrint and
QEMU. The focused test verifies the real renderer for every model and mode,
not the color appearance of physical ink.
