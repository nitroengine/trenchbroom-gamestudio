// paths.c - walks around in paths.wmb, a hall with three paths. C: the camera rides along one of them. W A S D or the arrow keys move, the mouse looks, I flips the mouse up and down, Esc ends.
#include <acknex.h>
#define PRAGMA_PATH "models"
#include <default.c>

var flip = 1;
function flip_mouse() { flip = -flip; }

// desc: Follows its path, round and round. Choose the path with the key "path" in TrenchBroom.
// skill1: Speed 10
action follow_path()
{
	var whole = path_length(me), dist = 0;
	VECTOR ahead;
	ANGLE way;
	while (whole > 0)
	{
		path_spline(me, my.x, dist);
		// face the way it's going
		path_spline(me, ahead, dist + 8);
		vec_sub(ahead, my.x);
		vec_to_angle(way, ahead);
		my.pan = way.pan;
		dist = cycle(dist + my.skill1 * time_step, 0, whole);
		wait(1);
	}
}

// C: the camera rides along the path called tour, and C again puts it back
var riding = 0;
function ride()
{
	riding = !riding;
	if (!riding) return;
	VECTOR before;
	vec_set(before, camera.x);
	ENTITY* guide = ent_create(NULL, nullvector, NULL);
	path_set(guide, "tour");
	var whole = path_length(guide), dist = 0;
	while (riding && whole > 0)
	{
		path_spline(guide, camera.x, dist);
		dist = cycle(dist + 9 * time_step, 0, whole);
		wait(1);
	}
	ptr_remove(guide);
	vec_set(camera.x, before);
	riding = 0;
}

function main()
{
	video_mode = 8;
	level_load("paths.wmb");
	wait(3);
	on_i = flip_mouse;
	on_c = ride;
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
		if (!riding && c_trace(camera.x, vector(camera.x + go.x * 3, camera.y + go.y * 3, camera.z), IGNORE_PASSABLE) == 0) vec_add(camera.x, go);
		wait(1);
	}
}
