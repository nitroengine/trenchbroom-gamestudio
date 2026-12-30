// yard.c - walks around in yard.wmb, a yard with a low sun and fog. W A S D or the arrow keys move, the mouse looks, I flips the mouse up and down, Esc ends.
#include <acknex.h>
#define PRAGMA_PATH "models"
#define PRAGMA_PATH "images"
#include <default.c>

var flip = 1;
function flip_mouse() { flip = -flip; }

// the sky: six pictures side by side - west, north, east, south, down, up
ENTITY* dusk = { type = "dusk+6.tga"; flags2 = SKY | CUBE | SHOW; layer = 1; }

function main()
{
	video_mode = 8;
	level_load("yard.wmb");
	wait(3);
	// the fog: color 1 from the level, starting 300 quants away, and hiding everything beyond 1500
	fog_color = 1;
	camera.fog_start = 300;
	camera.fog_end = 1500;
	on_i = flip_mouse;
	while (1)
	{
		// 0.12 = how fast the mouse turns
		camera.pan -= 0.12 * mickey.x;
		camera.tilt = clamp(camera.tilt - 0.12 * flip * mickey.y, -80, 80);
		var ahead = key_w - key_s + key_force.y;
		var side = key_d - key_a + key_force.x;
		VECTOR go;
		vec_set(go, vector(12 * ahead * time_step, -12 * side * time_step, 0));
		vec_rotate(go, vector(camera.pan, 0, 0));
		// stop 24 quants before a wall
		if (c_trace(camera.x, vector(camera.x + go.x * 3, camera.y + go.y * 3, camera.z), IGNORE_PASSABLE) == 0) vec_add(camera.x, go);
		wait(1);
	}
}
