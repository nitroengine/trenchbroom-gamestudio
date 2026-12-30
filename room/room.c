// room.c - walks around in room.wmb, the level made in TrenchBroom. W A S D or the arrow keys move, the mouse looks, I flips the mouse up and down, Esc ends.
#include <acknex.h>
#define PRAGMA_PATH "models"
#include <default.c>

var flip = 1;
function flip_mouse() { flip = -flip; }

// desc: Turns around on the spot.
// skill1: Speed 3
action turn_around()
{
	while (1)
	{
		my.pan += my.skill1 * time_step;
		wait(1);
	}
}

function main()
{
	video_mode = 8;
	level_load("room.wmb");
	wait(3);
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
