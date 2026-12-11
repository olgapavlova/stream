#include <stdio.h>
#include <gphoto2/gphoto2.h>

int main(void)
{
    Camera *camera;
    CameraFilePath photo;
    CameraFile *file;

    int result = gp_camera_new(&camera);
    if (result < 0)
        goto done;

    result = gp_camera_capture(camera, GP_CAPTURE_IMAGE, &photo, NULL);
    if (result >= 0) {
        result = gp_file_new(&file);
        if (result >= 0) {
            result = gp_camera_file_get(camera, photo.folder, photo.name,
                                        GP_FILE_TYPE_NORMAL, file, NULL);
            if (result >= 0)
                result = gp_file_save(file, photo.name);
            gp_file_free(file);
        }
    }

    gp_camera_unref(camera);

done:
    if (result < 0) {
        fprintf(stderr, "%s\n", gp_result_as_string(result));
        return 1;
    }

    printf("Сохранён: %s\n", photo.name);
    return 0;
}
