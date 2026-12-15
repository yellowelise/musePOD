/* Browser input for the headless simulator. SDL remains the renderer. */
static lv_point_t stream_point;
static bool stream_down;

int pod_output_volume(void)
{
    return dial.phase == DIAL_TURN && dial.tile == s_face ? dial.level : muse_settings_volume();
}

static void stream_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    data->point = stream_point;
    data->state = stream_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

void pod_pointer(int x, int y, bool down)
{
    if (!s_indev || !dial_read_panel) return;
    dial_read_panel = stream_read;
    if (down) stream_point = (lv_point_t){x, y};
    stream_down = down;
    lv_indev_read(s_indev);
}
