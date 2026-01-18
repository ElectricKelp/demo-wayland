/*
    signed electric kelp 2025

    lgplv2.0 sucka
*/
#include "checker-board.h"

static const struct wl_pointer_listener wl_pointer_listener;

static void
wl_seat_capabilities(void *data, struct wl_seat *wl_seat, uint32_t capabilities)
{
    struct context *app = data;

    bool have_pointer = capabilities & WL_SEAT_CAPABILITY_POINTER;
    if (have_pointer && app->wl_pointer == NULL)
    {
        app->wl_pointer = wl_seat_get_pointer(app->wl_seat);
        wl_pointer_add_listener(app->wl_pointer, &wl_pointer_listener, app);
    }
    else
    {
        wl_pointer_release(app->wl_pointer);
        app->wl_pointer = NULL;
    }
}

static void
wl_seat_name(void *data, struct wl_seat *wl_seat, const char *name)
{
    fprintf(stderr, "seat name: %s\n", name);
}

const struct wl_seat_listener wl_seat_listener = {
    .capabilities = wl_seat_capabilities,
    .name = wl_seat_name,
};

static void
wl_pointer_enter(void *data,
                 struct wl_pointer *wl_pointer,
                 uint32_t serial,
                 struct wl_surface *surface,
                 wl_fixed_t surface_x,
                 wl_fixed_t surface_y)
{
    struct context *app = data;
    app->pointer_event.event_mask |= POINTER_EVENT_ENTER;
    app->pointer_event.serial = serial;
    app->pointer_event.surface_x = surface_x;
    app->pointer_event.surface_y = surface_y;
}

static void
wl_pointer_leave(void *data,
                 struct wl_pointer *wl_pointer,
                 uint32_t serial,
                 struct wl_surface *surface)
{
    struct context *app = data;
    app->pointer_event.serial = serial;
    app->pointer_event.event_mask |= POINTER_EVENT_LEAVE;
}

static void
wl_pointer_motion(void *data,
                  struct wl_pointer *wl_pointer,
                  uint32_t time,
                  wl_fixed_t surface_x,
                  wl_fixed_t surface_y)
{
    struct context *app = data;
    app->pointer_event.event_mask |= POINTER_EVENT_MOTION;
    app->pointer_event.time = time;
    app->pointer_event.surface_x = surface_x;
    app->pointer_event.surface_y = surface_y;
}

static void
wl_pointer_button(void *data,
                  struct wl_pointer *wl_pointer,
                  uint32_t serial,
                  uint32_t time,
                  uint32_t button,
                  uint32_t state)
{
    struct context *app = data;
    app->pointer_event.event_mask |= POINTER_EVENT_BUTTON;
    app->pointer_event.serial = serial;
    app->pointer_event.time = time;
    app->pointer_event.button = button;
    app->pointer_event.state = state;
}

static void
wl_pointer_axis(void *data,
                struct wl_pointer *wl_pointer,
                uint32_t time,
                uint32_t axis,
                wl_fixed_t value)
{
    struct context *app = data;
    app->pointer_event.event_mask |= POINTER_EVENT_AXIS;
    app->pointer_event.time = time;
    app->pointer_event.axes[axis].valid = true;
    app->pointer_event.axes[axis].value = value;
}

static void
wl_pointer_handle_frame(struct context *app,
                        struct wl_pointer *wl_pointer,
                        struct pointer_event *event)
{
    if (event->event_mask & POINTER_EVENT_BUTTON)
    {
        if (event->state == WL_POINTER_BUTTON_STATE_PRESSED)
        {
            if (event->button == BTN_RIGHT)
                app->quit = true;
            else 
            {
                xdg_toplevel_move(app->xdg_toplevel, app->wl_seat, event->serial);
                fprintf(stderr, "serial: %d\n", event->serial);
            }
        }
    }
}

#ifndef NDEBUG
static void
wl_pointer_frame(void *data, struct wl_pointer *wl_pointer)
{
    struct context *app = data;
    struct pointer_event *event = &app->pointer_event;
    fprintf(stderr, "pointer frame @ %d: ", event->time);

    if (event->event_mask & POINTER_EVENT_ENTER)
    {
        fprintf(stderr,
                "entered %f, %f ",
                wl_fixed_to_double(event->surface_x),
                wl_fixed_to_double(event->surface_x));
    }
    if (event->event_mask & POINTER_EVENT_LEAVE)
    {
        fprintf(stderr, "leave");
    }
    if (event->event_mask & POINTER_EVENT_MOTION)
    {
        fprintf(stderr,
                "motion %f, %f ",
                wl_fixed_to_double(event->surface_x),
                wl_fixed_to_double(event->surface_x));
    }

    if (event->event_mask & POINTER_EVENT_BUTTON)
    {
        char *state = event->state == WL_POINTER_BUTTON_STATE_RELEASED
                          ? "released"
                          : "pressed";
        fprintf(stderr, "button %d %s ", event->button, state);
    }

    const uint32_t axis_events =
        POINTER_EVENT_AXIS | POINTER_EVENT_AXIS_SOURCE |
        POINTER_EVENT_AXIS_STOP | POINTER_EVENT_AXIS_DISCRETE;
    const char *axis_name[2] = {
        [WL_POINTER_AXIS_VERTICAL_SCROLL] = "vertical",
        [WL_POINTER_AXIS_HORIZONTAL_SCROLL] = "horizontal",
    };
    const char *axis_source[4] = {
        [WL_POINTER_AXIS_SOURCE_WHEEL] = "wheel",
        [WL_POINTER_AXIS_SOURCE_FINGER] = "finger",
        [WL_POINTER_AXIS_SOURCE_CONTINUOUS] = "continuous",
        [WL_POINTER_AXIS_SOURCE_WHEEL_TILT] = "wheel tilt",
    };
    if (event->event_mask & axis_events)
    {
        for (size_t i = 0; i < 2; i++)
        {
            if (!event->axes[i].valid)
                continue;
            fprintf(stderr, "%s axis ", axis_name[i]);
            if (event->event_mask & POINTER_EVENT_AXIS)
                fprintf(stderr,
                        "value %f ",
                        wl_fixed_to_double(event->axes[i].value));
            if (event->event_mask & POINTER_EVENT_AXIS_SOURCE)
                fprintf(stderr, "via %s ", axis_source[event->axis_source]);
            if (event->event_mask & POINTER_EVENT_AXIS_STOP)
                fprintf(stderr, "(stopped)");
            if (event->event_mask & POINTER_EVENT_AXIS_DISCRETE)
                fprintf(stderr, "discrete %d ", event->axes[i].discrete);
        }
    }

    fprintf(stderr, "\n");
    wl_pointer_handle_frame(app, wl_pointer, event);
    memset(event, 0, sizeof(*event));
}
#else
static void
wl_pointer_frame(void *data, struct wl_pointer *wl_pointer)
{
    struct context *app = data;
    struct pointer_event *event = &app->pointer_event;
    wl_pointer_handle_frame(app, wl_pointer, event);
    memset(event, 0, sizeof(*event));
}
#endif

static void
wl_pointer_axis_source(void *data,
                       struct wl_pointer *wl_pointer,
                       uint32_t axis_source)
{
    struct context *app = data;
    app->pointer_event.event_mask |= POINTER_EVENT_AXIS_SOURCE;
    app->pointer_event.axis_source = axis_source;
}

static void
wl_pointer_axis_stop(void *data,
                     struct wl_pointer *wl_pointer,
                     uint32_t time,
                     uint32_t axis)
{
    struct context *app = data;
    app->pointer_event.event_mask |= POINTER_EVENT_AXIS_STOP;
    app->pointer_event.time = time;
    app->pointer_event.axes[axis].valid = true;
}

static void
wl_pointer_axis_discrete(void *data,
                         struct wl_pointer *wl_pointer,
                         uint32_t axis,
                         int32_t discrete)
{
    struct context *app = data;
    app->pointer_event.event_mask |= POINTER_EVENT_AXIS_DISCRETE;
    app->pointer_event.axes[axis].valid = true;
    app->pointer_event.axes[axis].discrete = discrete;
}

static const struct wl_pointer_listener wl_pointer_listener = {
    .enter = wl_pointer_enter,
    .leave = wl_pointer_leave,
    .motion = wl_pointer_motion,
    .button = wl_pointer_button,
    .axis = wl_pointer_axis,
    .frame = wl_pointer_frame,
    .axis_source = wl_pointer_axis_source,
    .axis_stop = wl_pointer_axis_stop,
    .axis_discrete = wl_pointer_axis_discrete,
};
