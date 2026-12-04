#pragma once

#include <stdbool.h>
#include <stddef.h>

enum redblue_api
{
	REDBLUE_API_NONE,
	REDBLUE_API_DXGI,
	REDBLUE_API_GL,
	REDBLUE_API_VK,
};

struct redblue_args
{
	enum redblue_api api;
	bool list;
	// false: use the screen with the Windows primary desktop.
	bool target_given;
	// DXGI adapter index (as printed by --list); Vulkan matches it by LUID.
	unsigned adapter;
	// Output index of that adapter; the window is placed there.
	unsigned output;
	double seconds;
	// Borderless window covering the output (all APIs).
	bool fullscreen;
	// With --fullscreen: leave this many columns at the output's right edge
	// uncovered, so Windows keeps composing the window instead of presenting it
	// directly (independent flip) as it does for a window covering the output.
	unsigned inset;
	// Exclusive fullscreen. dxgi: SetFullscreenState. gl/vk: what GLFW's
	// glfwSetWindowMonitor does on Win32 with the monitor's current mode (a
	// WS_POPUP, WS_EX_TOPMOST window on the monitor rect).
	bool exclusive;
	// gl/vk with --exclusive: also ChangeDisplaySettingsExW(CDS_FULLSCREEN) to
	// the current mode. GLFW skips that call when the mode is unchanged.
	bool mode_set;
	// vk only: VK_EXT_full_screen_exclusive, application controlled, on a
	// borderless window covering the output.
	bool vk_fse;
	// vk only: one-layer swapchain (control run: same window, no stereo).
	bool mono;
	// vk only: swapchain present mode, 0 fifo (default), 1 mailbox, 2 immediate.
	unsigned vk_present_mode;
	bool vk_present_mode_given;
};

bool
redblue_parse_args(int argc, char **argv, struct redblue_args *out, char *error, size_t error_size);

struct redblue_screen
{
	unsigned adapter;
	unsigned output;
	long left;
	long top;
};

// The primary desktop starts at desktop coordinate 0,0. NULL when no screen does.
const struct redblue_screen *
redblue_find_primary(const struct redblue_screen *screens, size_t count);
