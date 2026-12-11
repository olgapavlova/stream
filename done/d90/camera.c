#include <stdio.h>
#include <gphoto2/gphoto2.h>

int main(void)
{
    Camera *camera;
    CameraText summary;
    int result = gp_camera_new(&camera);

    if (result >= 0) {
        result = gp_camera_get_summary(camera, &summary, NULL);
        gp_camera_unref(camera);
    }

    if (result < 0) {
        fprintf(stderr, "%s\n", gp_result_as_string(result));
        return 1;
    }

    puts(summary.text);
    return 0;
}
