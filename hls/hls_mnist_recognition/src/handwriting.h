#ifndef __HANDWRITING_H
#define __HANDWRITING_H
#include "hls_video.h"
#include <string.h>
#include <ap_int.h>
#include <math.h>

#define MAX_WIDTH  1706
#define MAX_HEIGHT 1279
#define VIDEO_WIDTH  1280
#define VIDEO_HEIGHT 720
#define MAX_PIXELS (MAX_WIDTH * MAX_HEIGHT)
#define MAX_DIGITS 16
#define DIGIT_GRID 28

// Change this one line for item (1): 2 / 3 / 4 / 5 hidden layers.
// 2 layers: {32, 16}
// 3 layers: {32, 16, 16}
// 4 layers: {32, 16, 16, 16}
// 5 layers: {32, 16, 16, 16, 16}
#define HLS_HIDDEN_LAYER_COUNT 4

// Change this one line for item (3): 112 or 140.
#define CAPTURE_REGION_SIZE 112

// Change this one line for item (4): BOX_COLOR_RED / BOX_COLOR_BLUE / BOX_COLOR_GREEN.
#define BOX_COLOR BOX_COLOR_BLUE

#define BOX_COLOR_RED   0
#define BOX_COLOR_BLUE  1
#define BOX_COLOR_GREEN 2

// Keep recognition work distributed across video lines instead of stalling
// after a full frame. Lower values reduce video back-pressure; higher values
// reduce recognition latency.
#define VIDEO_TOP_RECOG_CHUNK_STEPS 96
#define VIDEO_TOP_ROI_BANKS 4

#if (CAPTURE_REGION_SIZE != 112) && (CAPTURE_REGION_SIZE != 140)
#error "CAPTURE_REGION_SIZE must be 112 or 140"
#endif

#if (HLS_HIDDEN_LAYER_COUNT < 2) || (HLS_HIDDEN_LAYER_COUNT > 5)
#error "HLS_HIDDEN_LAYER_COUNT must be 2, 3, 4, or 5"
#endif

typedef hls::stream<ap_axiu<24,1,1,1> > AXI_STREAM;
typedef ap_axiu<24,1,1,1> AXI_PIXEL;
typedef hls::Mat<MAX_HEIGHT, MAX_WIDTH, HLS_8UC3> RGB_IMAGE;
typedef hls::Scalar<3, unsigned char> RGB_PIXEL;
typedef unsigned int DDR_PIXEL;

void net_top(volatile DDR_PIXEL *in_frame,
             volatile DDR_PIXEL *out_frame,
             volatile unsigned char *gray_buf,
             volatile unsigned char *seen_buf,
             volatile unsigned int *queue_buf,
             int width,
             int height,
             int min_pixels,
             int& digit_count,
             int& digit_out);

void video_top(AXI_STREAM& input_axi,
               AXI_STREAM& output_axi,
               float pix_dealed[784],
               float mnist_pix[10],
               int& digit_count,
               int& digit_out);

#endif
