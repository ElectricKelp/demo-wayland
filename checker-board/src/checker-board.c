/*
    signed electric kelp 2025

    lgplv2.0 sucka
*/
#include "checker-board.h"

static void
registry_handle_global(void *data,
                       struct wl_registry *wl_registry,
                       uint32_t name,
                       const char *interface,
                       uint32_t version)
{
    struct context *app = data;
    if (strcmp(interface, wl_compositor_interface.name) == 0)
    {
        app->compositor =
            wl_registry_bind(wl_registry, name, &wl_compositor_interface, 6);
    }
    else if (strcmp(interface, wl_shm_interface.name) == 0)
    {
        app->shm = wl_registry_bind(wl_registry, name, &wl_shm_interface, 1);
    }
    else if (strcmp(interface, xdg_wm_base_interface.name) == 0)
    {
        app->xdg_wm_base =
            wl_registry_bind(wl_registry, name, &xdg_wm_base_interface, 6);
        xdg_wm_base_add_listener(app->xdg_wm_base, &xdg_wm_base_listener, app);
    }
    else if (strcmp(interface, wl_seat_interface.name) == 0)
    {
        app->wl_seat =
            wl_registry_bind(wl_registry, name, &wl_seat_interface, 7);
        wl_seat_add_listener(app->wl_seat, &wl_seat_listener, app);
    }
}

static void
registry_handle_global_remove(void *data,
                              struct wl_registry *registry,
                              uint32_t name)
{
    struct context *app = data;
    if (app->compositor)
        wl_compositor_destroy(app->compositor);
    if (app->registry)
        wl_registry_destroy(app->registry);
    if (app->wl_seat)
        wl_seat_destroy(app->wl_seat);
    if (app->xdg_wm_base)
        xdg_wm_base_destroy(app->xdg_wm_base);
    /* TODO: exit app safely? */
}

static const struct wl_registry_listener registry_listener = {
    .global = registry_handle_global,
    .global_remove = registry_handle_global_remove,
};

static bool
capture_wayland(struct context *app)
{
    app->display = wl_display_connect(NULL);
    app->registry = wl_display_get_registry(app->display);
    wl_registry_add_listener(app->registry, &registry_listener, app);
    wl_display_roundtrip(app->display);
    return true;
}

static bool
setup_surface(struct context *app)
{
    app->image.data = stbi_load("window256.png",
                                &app->image.x,
                                &app->image.y,
                                &app->image.num_channels,
                                4);
    if (!app->image.data)
        return false;
    fprintf(stderr,
            "width: %d\nheight: %d\nchannels: %d\n",
            app->image.x,
            app->image.y,
            app->image.num_channels);

    app->wl_surface = wl_compositor_create_surface(app->compositor);
    app->xdg_surface =
        xdg_wm_base_get_xdg_surface(app->xdg_wm_base, app->wl_surface);
    xdg_surface_add_listener(app->xdg_surface, &xdg_surface_listener, app);
    app->xdg_toplevel = xdg_surface_get_toplevel(app->xdg_surface);
    xdg_toplevel_set_title(app->xdg_toplevel, "checker board");
    wl_surface_commit(app->wl_surface);

    struct wl_callback *cb = wl_surface_frame(app->wl_surface);
    wl_callback_add_listener(cb, &wl_surface_frame_listener, app);

    return true;
}

int
main(int argc, char *argv[])
{
    struct context app = {};
    capture_wayland(&app);
    if (!setup_surface(&app))
        return 1;
    while (wl_display_dispatch(app.display))
        if (app.quit)
            break;
    stbi_image_free(app.image.data);
    return 0;
}
