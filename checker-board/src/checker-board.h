/*
    signed electric kelp 2025

    lgplv2.0 sucka
*/
#ifndef SHM_H
#define SHM_H

#define _POSIX_C_SOURCE 200112L
#include "xdg/xdg-shell-client-protocol.h"
#include "stb/stb_image.h"
#include "stb/stb_image_resize2.h"
#include <errno.h>
#include <fcntl.h>
#include <linux/input-event-codes.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>

/* ===:: shm interface ::=== */
int
allocate_shm_file(size_t size);

/* ===:: seat interface ::=== */
enum pointer_event_mask
{
    POINTER_EVENT_ENTER = 1 << 0,
    POINTER_EVENT_LEAVE = 1 << 1,
    POINTER_EVENT_MOTION = 1 << 2,
    POINTER_EVENT_BUTTON = 1 << 3,
    POINTER_EVENT_AXIS = 1 << 4,
    POINTER_EVENT_AXIS_SOURCE = 1 << 5,
    POINTER_EVENT_AXIS_STOP = 1 << 6,
    POINTER_EVENT_AXIS_DISCRETE = 1 << 7,
};

struct pointer_event
{
    uint32_t event_mask;
    wl_fixed_t surface_x, surface_y;
    uint32_t button, state;
    uint32_t time;
    uint32_t serial;
    struct
    {
        bool valid;
        wl_fixed_t value;
        int32_t discrete;
    } axes[2];
    uint32_t axis_source;
};

extern const struct wl_seat_listener wl_seat_listener;

/* ===:: surface interface ::=== */
extern const struct wl_callback_listener wl_surface_frame_listener;
extern const struct xdg_wm_base_listener xdg_wm_base_listener;
extern const struct xdg_surface_listener xdg_surface_listener;

/* ===:: app context ::=== */
struct context
{
    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_shm *shm;
    struct wl_compositor *compositor;
    struct xdg_wm_base *xdg_wm_base;
    struct wl_seat *wl_seat;

    struct wl_surface *wl_surface;
    struct xdg_surface *xdg_surface;
    struct xdg_toplevel *xdg_toplevel;
    struct wl_keyboard *wl_keyboard;
    struct wl_pointer *wl_pointer;

    float offset;
    uint32_t last_frame;
    int width, height;
    bool closed;
    struct pointer_event pointer_event;
    bool quit;

    struct {
        int x;
        int y;
        int num_channels;
        unsigned char *data;
    } image;
    bool window_drawn;
};

#endif
