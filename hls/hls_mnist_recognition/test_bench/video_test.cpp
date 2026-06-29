#include "../src/handwriting.h"
#include "hls_opencv.h"
#include <stdio.h>

static void image_to_stream(IplImage *img, AXI_STREAM& src)
{
    for (int y = 0; y < VIDEO_HEIGHT; ++y) {
        const unsigned char *row = (const unsigned char*)img->imageData + y * img->widthStep;
        for (int x = 0; x < VIDEO_WIDTH; ++x) {
            AXI_PIXEL pix;
            const unsigned char b = row[x * 3 + 0];
            const unsigned char g = row[x * 3 + 1];
            const unsigned char r = row[x * 3 + 2];
            pix.data = ((ap_uint<24>)r << 16) | ((ap_uint<24>)g << 8) | (ap_uint<24>)b;
            pix.keep = 0x7;
            pix.strb = 0x7;
            pix.user = (x == 0 && y == 0) ? 1 : 0;
            pix.last = (x == VIDEO_WIDTH - 1) ? 1 : 0;
            pix.id = 0;
            pix.dest = 0;
            src.write(pix);
        }
    }
}

static int check_output_stream(AXI_STREAM& dst, int expected_frames, int& blue_box_pixels)
{
    int pixels = 0;
    int sof_count = 0;
    int last_count = 0;
    blue_box_pixels = 0;

    while (!dst.empty()) {
        AXI_PIXEL pix = dst.read();
        const int x = pixels % VIDEO_WIDTH;
        const int y = pixels / VIDEO_WIDTH;
        const unsigned int value = (unsigned int)pix.data;
        const unsigned char b = (unsigned char)(value & 0xff);
        const unsigned char g = (unsigned char)((value >> 8) & 0xff);
        const unsigned char r = (unsigned char)((value >> 16) & 0xff);

        if (pix.user) {
            ++sof_count;
        }
        if (pix.last) {
            ++last_count;
            if (x != VIDEO_WIDTH - 1) {
                printf("bad TLAST position at pixel %d x=%d y=%d\n", pixels, x, y);
                return 0;
            }
        }
        if (b == 0xff && g == 0x00 && r == 0x00) {
            ++blue_box_pixels;
        }
        ++pixels;
    }

    if (pixels != VIDEO_WIDTH * VIDEO_HEIGHT * expected_frames) {
        printf("bad output pixel count: %d\n", pixels);
        return 0;
    }
    if (sof_count != expected_frames) {
        printf("bad SOF count: %d\n", sof_count);
        return 0;
    }
    if (last_count != VIDEO_HEIGHT * expected_frames) {
        printf("bad TLAST count: %d\n", last_count);
        return 0;
    }
    return 1;
}

int main()
{
    int pass = 1;

    for (int digit = 0; digit < 10; ++digit) {
        char path[256];
        sprintf(path, "%d.png", digit);
        IplImage *img = cvLoadImage(path);
        if (!img) {
            sprintf(path, "../../../../%d.png", digit);
            img = cvLoadImage(path);
        }
        if (!img) {
            sprintf(path, "D:/Download/expreience/hls_test/hls/hls_mnist_recognition/%d.png", digit);
            img = cvLoadImage(path);
        }
        if (!img) {
            printf("failed to load digit image %d\n", digit);
            return 1;
        }
        if (img->width != VIDEO_WIDTH || img->height != VIDEO_HEIGHT || img->nChannels != 3) {
            printf("bad image format for %d: %dx%d ch=%d\n",
                   digit, img->width, img->height, img->nChannels);
            cvReleaseImage(&img);
            return 1;
        }

        AXI_STREAM src;
        AXI_STREAM dst;
        float pix_dealed[784];
        float mnist_pix[10];
        int digit_count = 0;
        int digit_out = -1;
        int blue_box_pixels = 0;

        const int frames = 3;
        for (int frame = 0; frame < frames; ++frame) {
            image_to_stream(img, src);
            video_top(src, dst, pix_dealed, mnist_pix, digit_count, digit_out);
        }

        const int stream_ok = check_output_stream(dst, frames, blue_box_pixels);
        printf("digit=%d count=%d out=%d blue_box_pixels=%d stream_ok=%d\n",
                digit, digit_count, digit_out, blue_box_pixels, stream_ok);

        if (!stream_ok || digit_count != 1 || digit_out != digit || blue_box_pixels <= 0) {
            pass = 0;
        }
        cvReleaseImage(&img);
    }

    if (!pass) {
        printf("VIDEO_TOP_CSIM_FAIL\n");
        return 1;
    }
    printf("VIDEO_TOP_CSIM_PASS\n");
    return 0;
}
