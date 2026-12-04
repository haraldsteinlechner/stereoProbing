#include "redblue_args.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;

static struct redblue_args
parse_ok(const char *what, int argc, char **argv)
{
	struct redblue_args args;
	char error[256] = "";
	if (!redblue_parse_args(argc, argv, &args, error, sizeof(error))) {
		fprintf(stderr, "FAIL %s: rejected: %s\n", what, error);
		failures++;
	}
	return args;
}

static void
parse_fails(const char *what, int argc, char **argv)
{
	struct redblue_args args;
	char error[256] = "";
	if (redblue_parse_args(argc, argv, &args, error, sizeof(error))) {
		fprintf(stderr, "FAIL %s: accepted\n", what);
		failures++;
	} else if (error[0] == '\0') {
		fprintf(stderr, "FAIL %s: rejected without message\n", what);
		failures++;
	}
}

static void
check(bool ok, const char *what)
{
	if (!ok) {
		fprintf(stderr, "FAIL %s\n", what);
		failures++;
	}
}

int
main(void)
{
	{
		char *argv[] = {"redblue", "--api=gl"};
		struct redblue_args a = parse_ok("defaults", 2, argv);
		check(a.api == REDBLUE_API_GL, "api gl");
		check(!a.list, "list off by default");
		check(!a.target_given, "no target means primary screen");
		check(a.seconds == 10.0, "seconds default to 10");
		check(!a.fullscreen, "windowed by default");
	}
	{
		char *argv[] = {"redblue", "--api=vk", "--adapter=2", "--output=1", "--seconds=2.5",
		                "--fullscreen"};
		struct redblue_args a = parse_ok("all options", 6, argv);
		check(a.api == REDBLUE_API_VK, "api vk");
		check(a.adapter == 2, "adapter 2");
		check(a.output == 1, "output 1");
		check(a.seconds == 2.5, "seconds 2.5");
		check(a.fullscreen, "fullscreen");
		check(a.target_given, "target given");
	}
	{
		char *argv[] = {"redblue", "--api=gl", "--output=1"};
		struct redblue_args a = parse_ok("output only", 3, argv);
		check(a.target_given && a.adapter == 0 && a.output == 1, "output only keeps adapter 0");
	}
	{
		const struct redblue_screen screens[] = {
		    {0, 0, 0, 0},       // primary
		    {0, 1, -2560, -1},  // left of primary
		    {1, 0, 2560, 173},  // other adapter, right of primary
		};
		const struct redblue_screen *p = redblue_find_primary(screens, 3);
		check(p == &screens[0], "primary is the screen at desktop origin");
		const struct redblue_screen other_primary[] = {
		    {0, 0, -2560, 0},
		    {1, 0, 0, 0},
		};
		check(redblue_find_primary(other_primary, 2) == &other_primary[1],
		      "primary on second adapter");
		check(redblue_find_primary(screens + 1, 2) == NULL, "no screen at origin");
		check(redblue_find_primary(NULL, 0) == NULL, "no screens");
	}
	{
		char *argv[] = {"redblue", "--api=dxgi"};
		check(parse_ok("dxgi", 2, argv).api == REDBLUE_API_DXGI, "api dxgi");
	}
	{
		char *argv[] = {"redblue", "--list"};
		struct redblue_args a = parse_ok("list", 2, argv);
		check(a.list, "list");
		check(a.api == REDBLUE_API_NONE, "list needs no api");
	}

	char *no_args[] = {"redblue"};
	parse_fails("no api", 1, no_args);
	char *unknown_api[] = {"redblue", "--api=metal"};
	parse_fails("unknown api", 2, unknown_api);
	char *unknown_flag[] = {"redblue", "--api=gl", "--stereo"};
	parse_fails("unknown flag", 3, unknown_flag);
	char *negative_adapter[] = {"redblue", "--api=gl", "--adapter=-1"};
	parse_fails("negative adapter", 3, negative_adapter);
	char *junk_output[] = {"redblue", "--api=gl", "--output=1x"};
	parse_fails("trailing junk in output", 3, junk_output);
	char *empty_adapter[] = {"redblue", "--api=gl", "--adapter="};
	parse_fails("empty adapter", 3, empty_adapter);
	char *zero_seconds[] = {"redblue", "--api=gl", "--seconds=0"};
	parse_fails("zero seconds", 3, zero_seconds);
	char *junk_seconds[] = {"redblue", "--api=gl", "--seconds=abc"};
	parse_fails("non-numeric seconds", 3, junk_seconds);
	{
		char *argv[] = {"redblue", "--api=dxgi", "--exclusive"};
		struct redblue_args a = parse_ok("dxgi exclusive", 3, argv);
		check(a.exclusive && !a.fullscreen, "exclusive is separate from borderless fullscreen");
	}
	{
		char *argv[] = {"redblue", "--api=gl", "--exclusive"};
		struct redblue_args a = parse_ok("gl exclusive", 3, argv);
		check(a.exclusive && !a.mode_set, "gl exclusive without mode set");
	}
	{
		char *argv[] = {"redblue", "--api=vk", "--exclusive", "--mode-set"};
		struct redblue_args a = parse_ok("vk exclusive mode set", 4, argv);
		check(a.exclusive && a.mode_set, "vk exclusive with mode set");
	}
	{
		char *argv[] = {"redblue", "--api=vk", "--vk-fse"};
		struct redblue_args a = parse_ok("vk fse", 3, argv);
		check(a.vk_fse && !a.exclusive && !a.fullscreen, "vk fse is its own window mode");
	}
	{
		char *argv[] = {"redblue", "--api=vk", "--exclusive", "--mono"};
		struct redblue_args a = parse_ok("vk exclusive mono", 4, argv);
		check(a.mono && a.exclusive, "mono control in the exclusive window");
	}
	char *mono_gl[] = {"redblue", "--api=gl", "--mono"};
	parse_fails("mono is vk only", 3, mono_gl);
	char *fse_gl[] = {"redblue", "--api=gl", "--vk-fse"};
	parse_fails("vk-fse is vk only", 3, fse_gl);
	char *fse_and_borderless[] = {"redblue", "--api=vk", "--vk-fse", "--fullscreen"};
	parse_fails("vk-fse with borderless", 4, fse_and_borderless);
	char *fse_and_exclusive[] = {"redblue", "--api=vk", "--vk-fse", "--exclusive"};
	parse_fails("vk-fse with exclusive", 4, fse_and_exclusive);
	char *mode_set_alone[] = {"redblue", "--api=vk", "--mode-set"};
	parse_fails("mode-set needs exclusive", 3, mode_set_alone);
	char *mode_set_dxgi[] = {"redblue", "--api=dxgi", "--exclusive", "--mode-set"};
	parse_fails("mode-set is not for dxgi", 4, mode_set_dxgi);
	char *exclusive_and_borderless[] = {"redblue", "--api=dxgi", "--exclusive", "--fullscreen"};
	parse_fails("exclusive with borderless", 4, exclusive_and_borderless);
	{
		char *argv[] = {"redblue", "--api=vk", "--fullscreen", "--inset=1"};
		struct redblue_args a = parse_ok("fullscreen with inset", 4, argv);
		check(a.fullscreen && a.inset == 1, "inset 1 with borderless fullscreen");
	}
	{
		char *argv[] = {"redblue", "--api=vk", "--fullscreen"};
		struct redblue_args a = parse_ok("fullscreen without inset", 3, argv);
		check(a.inset == 0, "no inset by default");
	}
	{
		char *argv[] = {"redblue", "--api=vk", "--exclusive", "--present-mode=mailbox"};
		struct redblue_args a = parse_ok("mailbox", 4, argv);
		check(a.vk_present_mode == 1 && a.vk_present_mode_given, "present mode mailbox");
	}
	{
		char *argv[] = {"redblue", "--api=vk"};
		struct redblue_args a = parse_ok("default present mode", 2, argv);
		check(a.vk_present_mode == 0 && !a.vk_present_mode_given, "fifo by default");
	}
	char *pm_gl[] = {"redblue", "--api=gl", "--present-mode=immediate"};
	parse_fails("present mode is vk only", 3, pm_gl);
	char *pm_bad[] = {"redblue", "--api=vk", "--present-mode=relaxed"};
	parse_fails("unknown present mode", 3, pm_bad);
	char *inset_windowed[] = {"redblue", "--api=vk", "--inset=1"};
	parse_fails("inset needs fullscreen", 3, inset_windowed);
	char *inset_exclusive[] = {"redblue", "--api=vk", "--exclusive", "--inset=1"};
	parse_fails("inset is not for exclusive", 4, inset_exclusive);
	char *inset_zero[] = {"redblue", "--api=vk", "--fullscreen", "--inset=0"};
	parse_fails("inset 0 rejected", 4, inset_zero);
	char *list_and_api[] = {"redblue", "--list", "--api=gl"};
	parse_fails("list with api", 3, list_and_api);

	if (failures == 0) {
		printf("redblue_args_test: all passed\n");
	}
	return failures == 0 ? 0 : 1;
}
