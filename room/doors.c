// doors.c - walks around in doors.wmb, the room with a door and a lift. W A S D or the arrow keys move, the mouse looks, I flips the mouse up and down, Esc ends.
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

// desc: A door that swings open when you come near.
// skill1: Angle 90
// skill2: Speed 8
// skill3: Distance 130
action swing_door()
{
	var closed = my.pan, open = 0;
	while (1)
	{
		if (vec_dist(camera.x, my.x) < my.skill3) open = minv(open + my.skill2 * time_step, abs(my.skill1));
		else open = maxv(open - my.skill2 * time_step, 0);
		my.pan = closed + open * sign(my.skill1);
		wait(1);
	}
}

// desc: A lift that goes up when you step on it, and comes back down.
// skill1: Height 88
// skill2: Speed 4
// skill3: Wait_seconds 2
action lift()
{
	var bottom = my.z, up = 0, alone = 100;
	while (1)
	{
		// is somebody standing on it?
		if (abs(camera.x - my.x) < my.max_x && abs(camera.y - my.y) < my.max_y) alone = 0;
		else alone += time_step / 16;
		if (alone < my.skill3) up = minv(up + my.skill2 * time_step, my.skill1);
		else up = maxv(up - my.skill2 * time_step, 0);
		my.z = bottom + up;
		wait(1);
	}
}

function main()
{
	video_mode = 8;
	level_load("doors.wmb");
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
		// stop 24 quants before a wall, looked for at eye height and at knee height
		if (c_trace(camera.x, vector(camera.x + go.x * 3, camera.y + go.y * 3, camera.z), IGNORE_PASSABLE) == 0)
			if (c_trace(vector(camera.x, camera.y, camera.z - 48), vector(camera.x + go.x * 3, camera.y + go.y * 3, camera.z - 48), IGNORE_PASSABLE) == 0)
				vec_add(camera.x, go);
		// the eyes stay 72 quants above whatever is underfoot, so the lift carries you
		if (c_trace(camera.x, vector(camera.x, camera.y, camera.z - 500), IGNORE_PASSABLE) > 0)
			camera.z += clamp(target.z + 72 - camera.z, -12 * time_step, 12 * time_step);
		wait(1);
	}
}
