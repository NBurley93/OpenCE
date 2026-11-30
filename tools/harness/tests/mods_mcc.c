/*
MODS_MCC.C (test)

Which of the mods' tag groups are played over a map when its tags load
(port/linux/game/mods.c: mods_tags_loaded and mods_update): every group on
an Xbox or Custom Edition map, only sounds on an MCC map (mcc_maps\<name>),
and every group again on the next map that is not one: test_mods_mcc.py
takes the code (under_test.inc).
*/

#include "harness.h"

/* each group's updates: how many, and the last one's arguments */
struct group_calls
{
	long count;
	boolean remove_all;
	boolean at_load;
};

static struct group_calls string_calls, bitmap_calls, sound_calls, model_calls;
static long unloads;

static long group_update(struct group_calls *calls, boolean remove_all, boolean at_load)
{
	calls->count++;
	calls->remove_all = remove_all;
	calls->at_load = at_load;
	return 1;
}

#define mod_strings_update(remove_all, at_load) group_update(&string_calls, remove_all, at_load)
#define mod_bitmaps_update(remove_all, at_load) group_update(&bitmap_calls, remove_all, at_load)
#define mod_sounds_update(remove_all, at_load) group_update(&sound_calls, remove_all, at_load)
#define mod_models_update(remove_all, at_load) group_update(&model_calls, remove_all, at_load)
#define mod_sounds_tags_unloaded() ((void)unloads++)
#define mod_bitmaps_tags_unloaded() ((void)0)
#define mod_models_tags_unloaded(give_back) ((void)(give_back))
#define mod_strings_tags_unloaded() ((void)0)

/* (mcc_cache.c: a level name in the mcc_maps folder) */
static boolean mcc_level_name(char const *name)
{
	return name && !strncmp(name, "mcc_maps\\", 9) && name[9];
}

#define csstrncpy(destination, source, count) strncpy(destination, source, count)
static unsigned long scans;
#define port_mods_scans() (scans)
#define port_mods_scan() ((void)scans++)
#define port_mods_played() (TRUE)

/* (mods.c's mods_globals and the functions under test) */
#include "under_test.inc"

static void calls_reset(void)
{
	memset(&string_calls, 0, sizeof(string_calls));
	memset(&bitmap_calls, 0, sizeof(bitmap_calls));
	memset(&sound_calls, 0, sizeof(sound_calls));
	memset(&model_calls, 0, sizeof(model_calls));
}

int main(int argc, char **argv)
{
	char const *case_name = argc > 1 ? argv[1] : "";

	/* an Xbox map's tags take every group's files */
	CASE("stock")
	{
		calls_reset();
		mods_tags_loaded("a10");
		CHECK(mods_globals.map_loaded && mods_globals.enabled, "the mods are on for the map");
		CHECK(!mods_globals.mcc, "an Xbox map is not an MCC map");
		CHECK(sound_calls.count == 1 && sound_calls.at_load && !sound_calls.remove_all, "sounds played at load");
		CHECK(string_calls.count == 1 && bitmap_calls.count == 1 && model_calls.count == 1,
			"strings %ld, bitmaps %ld, models %ld updates", string_calls.count, bitmap_calls.count, model_calls.count);
		CHECK(!strcmp(mods_globals.map_name, "a10"), "the map's name kept: %s", mods_globals.map_name);
	}

	/* an MCC map's tags take the mods' sounds, and nothing else */
	CASE("mcc")
	{
		calls_reset();
		mods_tags_loaded("mcc_maps\\2915693904\\b40");
		CHECK(mods_globals.map_loaded && mods_globals.enabled, "the mods are on for an MCC map");
		CHECK(mods_globals.mcc, "an MCC map is said to be one");
		CHECK(sound_calls.count == 1 && sound_calls.at_load && !sound_calls.remove_all,
			"sounds played at load (%ld updates)", sound_calls.count);
		CHECK(!string_calls.count && !bitmap_calls.count && !model_calls.count,
			"strings %ld, bitmaps %ld, models %ld updates", string_calls.count, bitmap_calls.count, model_calls.count);
	}

	/* the next map after an MCC map takes every group again, once the MCC
	map's sounds are let go */
	CASE("mcc-then-stock")
	{
		mods_tags_loaded("mcc_maps\\2915693904\\b40");
		calls_reset();
		unloads = 0;
		mods_tags_loaded("b40");
		CHECK(unloads == 1, "the MCC map's sounds let go (%ld)", unloads);
		CHECK(!mods_globals.mcc, "the Xbox map is not an MCC map");
		CHECK(sound_calls.count == 1 && string_calls.count == 1 && bitmap_calls.count == 1 && model_calls.count == 1,
			"sounds %ld, strings %ld, bitmaps %ld, models %ld updates", sound_calls.count, string_calls.count,
			bitmap_calls.count, model_calls.count);
	}

	return 0;
}
