> **Development Note:** This wrapper was built with AI assistance ("vibecoding") as an experimental hobby project. If you are against AI-assisted projects or are looking for a polished, hand-written release, please skip downloading this for now.

Annelids-Vita

An experimental PS Vita port loader for Annelids: Online Battle (cz.gdmt.AnnelidsDemo).
Disclaimer: This repository contains only the PS Vita loader wrapper (eboot.bin) and LiveArea assets. No copyrighted game files (libannelids.so or assets/) are included or distributed here. You must legally supply your own Android APK files.

Requirements

• A hacked PS Vita / PS TV running HENkaku / Enso
• kubridge.skprx installed and enabled under *KERNEL in ur0:tai/config.txt
• fd_fix.skprx installed and enabled under *KERNEL in ur0:tai/config.txt
• libshacccg.suprx extracted to ur0:data/ (required by vitaGL for runtime shader compilation)
• An ARMv7 (armeabi-v7a) Android APK of Annelids: Online Battle

Installation Instructions

1. Download Annelids.vpk from the Releases page and install it on your PS Vita using VitaShell.
2. Extract your ARMv7 (armeabi-v7a) Annelids: Online Battle APK (using 7-Zip or WinRAR).
3. On your PS Vita's memory card (ux0:), create a folder at ux0:data/annelids/.
4. Copy these two items from your extracted APK into ux0:data/annelids/:
	• lib/armeabi-v7a/libannelids.so → ux0:data/annelids/libannelids.so
	• assets/ (entire folder) → ux0:data/annelids/assets/
5. Launch Annelids from your LiveArea home screen. (The ux0:data/annelids/save/ folder is created automatically on first launch).

Current Status (v0.1-alpha)

• Custom LiveArea bubble, background, startup gate, and splash screen
• Native ARMv7 .so memory loading via so_util and kubridge
• OpenGL ES 2.0 rendering bridge via vitaGL
• AAssetManager filesystem redirection to ux0:data/annelids/assets/
• Audio playback bridge (ThreadedSoundPool -> SDL2_mixer)
• Full physical PS Vita button & dual-analog stick mapping (nativeKey / nativeMotion)

Building from Source
bash
mkdir build && cd build
cmake ..
make

## Credits

* **Michal Šrajer (GDMT)** — Original creator and developer of *Annelids: Online Battle*
* **Rinnegatamante** — Creator of `vitaGL`, `so_util`, and `FalsoJNI`
* **TheFlow** — Creator of `kubridge` and `fd_fix`
