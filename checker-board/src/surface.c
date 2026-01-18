/*
    signed electric kelp 2025

    lgplv2.0
*/
#include "checker-board.h"

/* ===:: wl section ::=== */
static void
wl_buffer_release(void *data, struct wl_buffer *wl_buffer)
{
    wl_buffer_destroy(wl_buffer);
}

static const struct wl_buffer_listener wl_buffer_listener = {
    .release = wl_buffer_release,
};

static struct wl_buffer *
draw_frame(struct context *app)
{
    const int width = 128, height = 128;
    int stride = width * 4;
    int size = stride * height;

    int fd = allocate_shm_file(size);
    if (fd == -1)
        return NULL;

    uint32_t *data =
        mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (data == MAP_FAILED)
    {
        close(fd);
        return NULL;
    }

    struct wl_shm_pool *pool = wl_shm_create_pool(app->shm, fd, size);
    struct wl_buffer *buffer = wl_shm_pool_create_buffer(
        pool, 0, width, height, stride, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    close(fd);

    uint32_t *pixels = (uint32_t*)app->image.data;
    for (int y = 0; y < height; ++y)
    {
        size_t image_width = y * app->image.x;
        for (int x = 0; x < width; ++x)
        {
            uint32_t pixel = pixels[image_width + x];
            /* 0xabgr -> 0xargb */
            pixel = (pixel & 0x00ff0000) >> 16 | (pixel & 0x000000ff) << 16 | (pixel & 0xff00ff00);
            data[y * width + x] = pixel;
        }
    }

    int offset = (int)app->offset % 8;
    for (int y = 17; y < 124; ++y)
    {
        for (int x = 4; x < 126; x++)
        {
            if (((x + offset) + (y + offset) / 8 * 8) % 16 < 8)
                data[y * width + x] = 0xFFFF0000;
            else
                data[y * width + x] = 0xFFFFFFFF;
        }
    }

    munmap(data, size);
    wl_buffer_add_listener(buffer, &wl_buffer_listener, NULL);
    return buffer;
}

static void
wl_surface_frame_done(void *data, struct wl_callback *cb, uint32_t time)
{
    wl_callback_destroy(cb);

    struct context *app = data;
    cb = wl_surface_frame(app->wl_surface);
    wl_callback_add_listener(cb, &wl_surface_frame_listener, app);

    if (app->last_frame != 0)
    {
        int elapsed = time - app->last_frame;
        app->offset += elapsed / 1000.0 * 24;
    }

    struct wl_buffer *buffer = draw_frame(app);
    wl_surface_attach(app->wl_surface, buffer, 0, 0);
    wl_surface_damage_buffer(app->wl_surface, 0, 0, INT32_MAX, INT32_MAX);
    wl_surface_commit(app->wl_surface);

    app->last_frame = time;
}

const struct wl_callback_listener wl_surface_frame_listener = {
    .done = wl_surface_frame_done,
};

/* ===:: xdg section ::=== */
static void
xdg_wm_base_ping(void *data, struct xdg_wm_base *xdg_wm_base, uint32_t serial)
{
    xdg_wm_base_pong(xdg_wm_base, serial);
}

const struct xdg_wm_base_listener xdg_wm_base_listener = {
    .ping = xdg_wm_base_ping,
};

static void
xdg_surface_configure(void *data,
                      struct xdg_surface *xdg_surface,
                      uint32_t serial)
{
    struct context *app = data;
    xdg_surface_ack_configure(xdg_surface, serial);

    struct wl_buffer *buffer = draw_frame(app);
    wl_surface_attach(app->wl_surface, buffer, 0, 0);
    wl_surface_commit(app->wl_surface);
}

const struct xdg_surface_listener xdg_surface_listener = {
    .configure = xdg_surface_configure,
};
