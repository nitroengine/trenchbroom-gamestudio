// hills.c - walks through hills.wmb, a valley made of terrain. W A S D or the arrow keys move, the mouse looks, I flips the mouse up and down, Esc ends.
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
	level_load("hills.wmb");
	wait(3);
	fog_color = 1;
	camera.fog_start = 600;
	camera.fog_end = 6000;
	camera.clip_far = 8000;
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
		// the eyes stay 72 quants above whatever is underfoot, up and down the hills
		if (c_trace(camera.x, vector(camera.x, camera.y, camera.z - 500), IGNORE_PASSABLE) > 0)
			camera.z += clamp(target.z + 72 - camera.z, -12 * time_step, 12 * time_step);
		wait(1);
	}
}
