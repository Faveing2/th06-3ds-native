# Touhou Koumakyou ~ the Embodiment of Scarlet Devil 3ds Edition

<p align="center">
  <img src="icon.png" width="10%" />
</p>

This project is a port of [GensokyoClub's Th06 Decomplilation](https://github.com/GensokyoClub/th06) to the 3ds using the Citro3d graphics library.

*Compatible with new3ds and old3ds models, however performance can struggle on the old3ds*

# Features

- Switch between 5:3 and 4:3 aspect ratio using display mode in options.
- Experimental stereoscopic 3d rendering support
- 800px antialiased mode support (Use select to change modes)
- Smooth audio playback via [Opendsp](https://github.com/Cellenseres/OpenDSP)

# Screenshots

<p float="left">
  <img src="assets/Touhou 6_02.11.26_11.04.49.146.png" width="30%" />
  <img src="assets/Touhou 6_02.11.26_11.05.11.755.png" width="30%" />
  <img src="assets/Touhou 6_02.11.26_11.06.52.133.png" width="30%" />
</p>

# Installing

Obtain the following files/folders from a legally obtained copy of Touhou 6 (v1.02) and copy the following into a folder `th06` on the root of your 3ds sdcard.

```
sdmc
 |- th06
     |- bgm/
     |- 紅魔郷CM.DAT
     |- 紅魔郷ED.DAT
     |- 紅魔郷IN.DAT
     |- 紅魔郷MD.DAT
     |- 紅魔郷ST.DAT
     |- 紅魔郷TL.DAT
     |- msgothic.ttc
```
*kochi-gothic can be used just rename the file to msgothic.ttc*

Download and install the CIA/3dsx file from the releases section or scan this QR code in FBI:

![FBI install QR code](assets/v1.3.0.png)

# Updating

Download/install the latest release from the QR code above or the releases. No need to update any files on your 3ds.

# Building

### Dependencies
- `SDL2`
- `SDL2_image`
- `SDL2_ttf`
- `Opendsp`

Clone the SDL repositories

`git clone https://github.com/libsdl-org/SDL.git -b SDL2`

`git clone https://github.com/libsdl-org/SDL_image.git -b SDL2`

`git clone https://github.com/libsdl-org/SDL_ttf.git -b SDL2`

`git clone https://github.com/Cellenseres/OpenDSP`

Run the following in each SDL repository
```
cmake -S. -Bbuild -DCMAKE_TOOLCHAIN_FILE="$DEVKITPRO/cmake/3DS.cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build
```

Run the following for OpenDSP
```
make -C library install
```

Clone this repository and run
```
make
```

# Future Work
- Settings menu to adjust various graphic options
- Old3ds performance improvement
- Allow 3ds buttons to be remapped
- TH6NC soundtrack converter
- TH06 Classic steam asset converter (maybe)

# AI Disclaimer
AI was used to aid in debugging code. However all changes from GensokyoClub's source code was written by myself. 

# Credits

This project would not be possible without the amazing work put into https://github.com/GensokyoClub/th06. 

Base code was based on the portable branch of https://github.com/GensokyoClub/th06

Zun for creating Touhou
