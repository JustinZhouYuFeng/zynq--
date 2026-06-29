#include "../src/handwriting.h"
#include "hls_opencv.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <windows.h>
#endif

static DDR_PIXEL pack_bgr(unsigned char b, unsigned char g, unsigned char r)
{
    return ((DDR_PIXEL)r << 16) | ((DDR_PIXEL)g << 8) | (DDR_PIXEL)b;
}

int main()
{
    printf("loading test image...\n");
    fflush(stdout);
    const char *image_path = "test.jpg";
    IplImage *src_img = cvLoadImage(image_path);
    if (!src_img) {
        image_path = "../../../../test_bench/test.jpg";
        src_img = cvLoadImage(image_path);
    }
    if (!src_img) {
        image_path = "D:/Download/expreience/hls_test/hls/hls_mnist_recognition/test_bench/test.jpg";
        src_img = cvLoadImage(image_path);
    }
    if (!src_img) {
        printf("failed to load test.jpg\n");
        return 1;
    }
    printf("loaded image: %s\n", image_path);
    fflush(stdout);

    if (src_img->width != MAX_WIDTH || src_img->height != MAX_HEIGHT || src_img->nChannels != 3) {
        printf("unexpected image format: %dx%d channels=%d, expected %dx%d channels=3\n",
               src_img->width, src_img->height, src_img->nChannels, MAX_WIDTH, MAX_HEIGHT);
        cvReleaseImage(&src_img);
        return 1;
    }

    DDR_PIXEL *in_frame = (DDR_PIXEL*)calloc(MAX_PIXELS, sizeof(DDR_PIXEL));
    DDR_PIXEL *out_frame = (DDR_PIXEL*)calloc(MAX_PIXELS, sizeof(DDR_PIXEL));
    unsigned char *gray_buf = (unsigned char*)calloc(MAX_PIXELS, sizeof(unsigned char));
    unsigned char *seen_buf = (unsigned char*)calloc(MAX_PIXELS, sizeof(unsigned char));
    unsigned int *queue_buf = (unsigned int*)calloc(MAX_PIXELS, sizeof(unsigned int));
    if (!in_frame || !out_frame || !gray_buf || !seen_buf || !queue_buf) {
        printf("failed to allocate DDR simulation buffers\n");
        cvReleaseImage(&src_img);
        free(in_frame);
        free(out_frame);
        free(gray_buf);
        free(seen_buf);
        free(queue_buf);
        return 1;
    }

    printf("copying image to DDR input buffer...\n");
    fflush(stdout);
    for (int y = 0; y < src_img->height; ++y) {
        const unsigned char *row = (const unsigned char*)src_img->imageData + y * src_img->widthStep;
        for (int x = 0; x < src_img->width; ++x) {
            const unsigned char b = row[x * 3 + 0];
            const unsigned char g = row[x * 3 + 1];
            const unsigned char r = row[x * 3 + 2];
            in_frame[y * MAX_WIDTH + x] = pack_bgr(b, g, r);
        }
    }

    printf("calling net_top DDR IP...\n");
    fflush(stdout);
    int digit_count = 0;
    int digit_out = -1;
    net_top(in_frame, out_frame, gray_buf, seen_buf, queue_buf,
            src_img->width, src_img->height, 150, digit_count, digit_out);
    printf("digit_count=%d digit_out=%d\n", digit_count, digit_out);
    fflush(stdout);

    IplImage *dst_img = cvCreateImage(cvGetSize(src_img), src_img->depth, src_img->nChannels);
    for (int y = 0; y < dst_img->height; ++y) {
        unsigned char *row = (unsigned char*)dst_img->imageData + y * dst_img->widthStep;
        for (int x = 0; x < dst_img->width; ++x) {
            const DDR_PIXEL p = out_frame[y * MAX_WIDTH + x];
            row[x * 3 + 0] = (unsigned char)(p & 0xff);
            row[x * 3 + 1] = (unsigned char)((p >> 8) & 0xff);
            row[x * 3 + 2] = (unsigned char)((p >> 16) & 0xff);
        }
    }

    printf("saving output image...\n");
    fflush(stdout);
    if (!cvSaveImage("out_test.jpg", dst_img)) {
        printf("failed to save out_test.jpg\n");
        cvReleaseImage(&src_img);
        cvReleaseImage(&dst_img);
        free(in_frame);
        free(out_frame);
        free(gray_buf);
        free(seen_buf);
        free(queue_buf);
        return 1;
    }
    printf("saved result image: out_test.jpg\n");
    fflush(stdout);
#ifdef _WIN32
    ShellExecuteA(NULL, "open", "out_test.jpg", NULL, NULL, SW_SHOWNORMAL);
#endif

    cvReleaseImage(&src_img);
    cvReleaseImage(&dst_img);
    free(in_frame);
    free(out_frame);
    free(gray_buf);
    free(seen_buf);
    free(queue_buf);
    return 0;
}
