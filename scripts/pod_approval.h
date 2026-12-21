/* agent.status is a notification for the entire account. It is not a
 * decision token. Never turn it into a chat message or an inferred consent. */
static lv_obj_t *pod_approval;
static void pod_approval_update(bool pending, bool calling, muse_mode_t mode)
{
    static bool was_pending, in_this_call;
    if (!calling || !pending) in_this_call = false;
    else if (!was_pending) in_this_call = true;
    was_pending = pending;
    bool show = pending && mode != MUSE_MODE_LISTENING && !muse_state_asleep() &&
                !muse_passcode_ui_locked_face() && !muse_passcode_ui_covering() &&
                !muse_options_ui_open() && lv_obj_has_flag(s_pair, LV_OBJ_FLAG_HIDDEN);
    if (!show) {
        if (pod_approval) lv_obj_add_flag(pod_approval, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    if (!pod_approval) {
        pod_approval = lv_label_create(s_face);
        lv_obj_set_style_text_font(pod_approval, &lv_font_montserrat_20, 0);
        lv_obj_set_style_text_align(pod_approval, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(pod_approval, lv_color_hex(0x9effe1), 0);
        lv_obj_set_style_bg_color(pod_approval, lv_color_hex(0x0c3636), 0);
        lv_obj_set_style_bg_opa(pod_approval, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(pod_approval, 18, 0);
        lv_obj_set_style_pad_ver(pod_approval, 5, 0);
        lv_obj_set_width(pod_approval, 226);
        lv_obj_align(pod_approval, LV_ALIGN_TOP_MID, 0, 51);
    }
    const char *hint = in_this_call ? "Rispondi a voce\nTieni il blu" :
                                     "Accetta o rifiuta\nnell'app Muse";
    if (strcmp(lv_label_get_text(pod_approval), hint)) lv_label_set_text_static(pod_approval, hint);
    lv_obj_remove_flag(pod_approval, LV_OBJ_FLAG_HIDDEN);
}
