# Kwilm Klipper

A soft clipper VST3 for FL Studio (Windows, 64-bit). Black hair, flat top, clean edges.

You do **not** install anything on your PC. GitHub builds the plugin for you on its own servers.

## Get the plugin (about 10 minutes, once)

1. **Make a private repo.** On github.com: click **+** (top right) -> **New repository**. Name it anything
   (for example `kwilm-klipper`), choose **Private**, click **Create repository**.
2. **Unzip this zip** somewhere on your PC.
3. **Drag all the files in.** On the new repo page click **uploading an existing file**. Select everything
   inside the unzipped folder (the `Source` folder, `CMakeLists.txt`, `README.md` **and the `.github` folder**)
   and drag it all into the browser. Click **Commit changes** at the bottom.
   - Can't see the `.github` folder? In File Explorer, click **View -> Show -> Hidden items**.
   - If the drag doesn't take the `.github` folder, click **Add file -> Create new file**, type
     `.github/workflows/build.yml` as the name (typing the slashes makes the folders), paste in the
     contents of `build.yml` from the zip, and commit.
4. **Open the Actions tab** at the top of the repo. A run called *Build Kwilm Klipper (Windows VST3)* starts
   by itself. If Actions asks you to enable workflows, click the green button. The first build takes
   roughly 5-10 minutes (it downloads and compiles JUCE).
   No run? Click the workflow name on the left, then **Run workflow**.
5. **Download the artifact.** When the run shows a green tick, click it and scroll to **Artifacts** at the
   bottom. Click **Kwilm-Klipper-VST3-Windows** to download a zip, then unzip it.
   Inside you will find a folder named `Kwilm Klipper.vst3`.
6. **Copy the plugin.** Copy the whole `Kwilm Klipper.vst3` folder into
   `C:\Program Files\Common Files\VST3`  (Windows will ask for admin permission, say yes).
7. **Rescan in FL Studio.** Options -> Manage plugins -> **Find installed plugins** (make sure the VST3 folder
   is in the scan list). Then find **Kwilm Klipper** in the plugin database under Installed -> Effects.

### Easier download (optional)

Every time you push to `main`, the build also publishes a plain zip on your repo's **Releases** page
(right-hand side of the repo page -> **Latest build**). Click **Kwilm-Klipper-VST3-Windows.zip**, unzip it,
and copy the `Kwilm Klipper.vst3` folder as in step 6. No digging through Actions needed.

## If the build goes red

Click the failed run -> click the red step -> copy the error text (the lines that say `error`) and paste it
back to Claude. That is all that's needed to fix it.

## The controls

| Control | What it does |
|---|---|
| **Height** | Input drive, 0 to 30 dB. Pushes the signal up into the flat top. |
| **Flat top** | The ceiling, -24 to 0 dB. Nothing clipped goes above this. Lower it to clip earlier. |
| **Fade** | Knee softness. 0% is a hard flat top, 100% is fully rounded. |
| **Edge** | Makes the positive peaks sharper and the negative peaks softer, which adds even harmonics. The blue line in the display shows the negative side. |
| **Mix** | Dry/wet. The dry signal is delay-matched, so parallel clipping stays in phase. |
| **Curve** | Shape of the rounded part: Tanh (smooth), Cubic (tighter, finite), Arctan (slow, wide). |
| **Oversampling** | Off, 2x, 4x, 8x. Higher = less aliasing, a few more samples of latency (reported to FL Studio automatically). |

Display: the black "hair" is the transfer curve. Steeper front = more Height, flat top = the ceiling,
rounded corner = Fade. The dot is your live input level. Meters: **Shaved** is how many dB the peaks were cut.

## Presets

Click the preset name at the top right for the list, or use the arrows. A dot appears next to the name once you
move a knob away from the preset. The default sound is **Murfee**. Others: High Top, Low Fade, Mid Fade,
Line Up, Edge Up, Waves, Drum Bus Shave, 808 Block, Master Taper, Parallel Crop, Vocal Brush, Clean Slate.

## Files

- `Source/KlipperDSP.h`: the sound engine (clipper curves, oversampler, smoothing).
- `Source/PluginProcessor.*`, `Source/PluginEditor.*`, `Source/UI.h`: the plugin and its interface.
- `Source/Presets.h`: the preset list.
- `CMakeLists.txt` and `.github/workflows/build.yml`: the build recipe GitHub runs.
- `tests/dsp_test.cpp`: offline checks of the engine. You can ignore it.

JUCE is downloaded automatically by the build (version 8.0.14).
