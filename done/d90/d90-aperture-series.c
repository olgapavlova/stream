#include <gphoto2/gphoto2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { STEPS = 5, FRAME_COUNT = 2 * STEPS + 1 };

static int set_config(Camera *camera, const char *name, CameraWidget *widget,
                      const char *value)
{
    int result = gp_widget_set_value(widget, value);
    if (result >= 0)
        result = gp_camera_set_single_config(camera, name, widget, NULL);

    if (result < 0)
        fprintf(stderr, "%s = %s: %s\n", name, value,
                gp_result_as_string(result));
    return result;
}

static int capture_series(Camera *camera, CameraWidget *aperture)
{
    const char *current;
    const char *series[FRAME_COUNT];
    int result = gp_widget_get_value(aperture, &current);
    if (result < 0)
        return result;

    printf("Исходная диафрагма: %s\n", current);

    int count = gp_widget_count_choices(aperture);
    if (count < 0)
        return count;

    int center = -1;
    for (int i = 0; i < count; i++) {
        const char *choice;
        result = gp_widget_get_choice(aperture, i, &choice);
        if (result < 0)
            return result;
        if (strcmp(choice, current) == 0) {
            center = i;
            break;
        }
    }

    if (center < STEPS || center + STEPS >= count) {
        fputs("Нет пяти соседних значений диафрагмы с каждой стороны.\n",
              stderr);
        return GP_ERROR_BAD_PARAMETERS;
    }

    for (int i = 0; i < FRAME_COUNT; i++) {
        result = gp_widget_get_choice(aperture, center - STEPS + i, &series[i]);
        if (result < 0)
            return result;
    }

    for (int i = 0; i < FRAME_COUNT; i++) {
        CameraFilePath photo;
        result = set_config(camera, "f-number", aperture, series[i]);
        if (result < 0)
            break;

        printf("[%d/%d] %s\n", i + 1, FRAME_COUNT, series[i]);
        fflush(stdout);
        result = gp_camera_capture(camera, GP_CAPTURE_IMAGE, &photo, NULL);
        if (result < 0)
            break;

        printf("  %s/%s\n", photo.folder, photo.name);
    }

    int restore = set_config(camera, "f-number", aperture, series[STEPS]);
    return result < 0 ? result : restore;
}

static int shoot_to_card(Camera *camera, CameraWidget *target, CameraWidget *aperture)
{
    const char *current;
    const char *card;
    int result = gp_widget_get_value(target, &current);
    if (result < 0)
        return result;

    /* For the Nikon capturetarget widget, choice 1 is the memory card. */
    result = gp_widget_get_choice(target, 1, &card);
    if (result < 0)
        return result;
    if (strcmp(current, card) == 0)
        return capture_series(camera, aperture);

    char *original = strdup(current);
    if (!original)
        return GP_ERROR_NO_MEMORY;

    result = set_config(camera, "capturetarget", target, card);
    if (result >= 0)
        result = capture_series(camera, aperture);

    int restore = set_config(camera, "capturetarget", target, original);
    free(original);
    return result < 0 ? result : restore;
}

int main(void)
{
    Camera *camera;
    CameraWidget *aperture = NULL;
    CameraWidget *target = NULL;

    int result = gp_camera_new(&camera);
    if (result >= 0) {
        result = gp_camera_get_single_config(camera, "f-number", &aperture, NULL);
        if (result >= 0)
            result = gp_camera_get_single_config(camera, "capturetarget", &target, NULL);
        if (result >= 0)
            result = shoot_to_card(camera, target, aperture);

        if (target)
            gp_widget_free(target);
        if (aperture)
            gp_widget_free(aperture);
        gp_camera_unref(camera);
    }

    if (result < 0) {
        fprintf(stderr, "Серия остановлена: %s\n", gp_result_as_string(result));
        return 1;
    }
    return 0;
}
