# TrenchBroom for GameStudio

Build levels in [TrenchBroom](https://github.com/TrenchBroom/TrenchBroom), press Compile, and run them in 3D GameStudio A8. WED isn't needed: it uses GameStudio's own map compiler.

**[Download the zip](https://github.com/nitroengine/trenchbroom-gamestudio/releases/latest/download/TrenchBroom-GameStudio.zip)**, unpack it, and start `Setup.exe`. The full instructions are in `README.txt` inside.

Still in testing. It was made on Linux and tested with Wine; version 0.1 has also been used on Windows.

**Your main script:** with nothing selected, open the Entity page and fill in `script`, for example `main.c`. It's saved in the level. **Run > Compile Map > Build and run** builds the level and starts that script, and **Run > Launch Engine** starts it without building.

**The map compiler's settings:** **Run > Compile Map > Build with settings...** opens the same Map Compiler window as WED. Your choices are kept in `map_compiler.txt` in the project folder, and the other builds use them too.

**Models:** put your `.mdl` files in the project folder, run **Run > Compile Map > Update models and actions**, then **File > Reload Entity Definitions**. They're in the Entity Browser with their pictures: drag one into the level and choose its action, skills, flags and size. Actions and skill names are read from your scripts, with the same comments WED uses (`// skill1: Speed 5`).

**Doors and lifts:** build the moving part from blocks, select them, right-click, **Create Brush Entity > Gs > mover**. Choose its action, and with `hinge` the side it turns around. `room/doors.map` has a door and a lift, with their actions in `room/doors.c`.

**Sun, light and fog:** with nothing selected, the Entity page has the sun's color and direction, the ambient light and four fog colors, each with a color picker. Your script turns the fog on: `fog_color = 1; camera.fog_start = 300; camera.fog_end = 1500;`. Mark the sides around the level as **Sky** on the Face page and they show the sky from your script. `room/yard.map` is a yard at dusk with all of it.

**Paths:** each point of a path is a small object. Right-click, **Create Point Entity > Gs > path**, name the points `walk1`, `walk2`, `walk3` in `point`, and say in `next` where the line goes. TrenchBroom draws the lines, and paths can fork. On a model or moving part, fill in `path`. `room/paths.map` has three paths: a barrel, a flying platform and a camera ride.

**Terrain:** put the `.hmp` file in the project folder like a model, and drag it into the level. TrenchBroom shows its hills and colors. Hills and blocks throw baked shadows on it. `room/hills.map` is a small valley with a ruin.

**Old WED levels:** put the `.wmp` in the project folder with its `.wad` files and models, then **Run > Compile Map > Convert old WED levels (.wmp)**. Each one gets a `.map` beside it, which you open with **File > Open**. You can also drop a `.wmp` on `Setup.exe`. The `.wmp` isn't changed. Levels from A4 to A8 work; paths come across from A7 and A8 levels only.

**Works:** blocks with their textures, static and dynamic lights, baked shadows, sounds, the camera start, sun color and direction, ambient light, fog colors, sky, starting the game with your own main script, the map compiler's own settings, BSP levels, models with actions and skills, doors and lifts made from blocks, paths, terrain, opening old WED levels.

**Doesn't work:** regions, and blocks with a dent in them, are left out of converted levels, and it tells you. On a few slanted or turned sides the texture can sit differently than in WED.

Build the converter: `i686-w64-mingw32-g++ -std=c++17 -O2 -static -s source/tb2gs.cpp -o Setup.exe -lshell32 -lole32`

zlib license. Not connected with TrenchBroom or Conitec. No GameStudio files are included.
