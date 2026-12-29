# TrenchBroom for GameStudio

Build levels in [TrenchBroom](https://github.com/TrenchBroom/TrenchBroom), press Compile, and run them in 3D GameStudio A8. WED isn't needed: it uses GameStudio's own map compiler.

**[Download the zip](https://github.com/nitroengine/trenchbroom-gamestudio/releases/latest/download/TrenchBroom-GameStudio.zip)**, unpack it, and start `Setup.exe`. The full instructions are in `README.txt` inside.

This is a first test version. It was made on Linux and tested with Wine, not yet on real Windows.

**Works:** blocks with their textures, static and dynamic lights, baked shadows, sounds, the camera start, sun direction.

**Not yet:** models with actions and skills, doors and lifts made from blocks, sun and fog colors, paths, terrain, opening old `.wmp` levels, BSP levels.

Build the converter: `i686-w64-mingw32-g++ -std=c++17 -O2 -static -s source/tb2gs.cpp -o Setup.exe -lshell32 -lole32`

zlib license. Not connected with TrenchBroom or Conitec. No GameStudio files are included.
