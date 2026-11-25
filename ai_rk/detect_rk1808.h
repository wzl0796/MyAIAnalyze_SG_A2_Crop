/****************************************************************************
 *
 *    Copyright (c) 2017 - 2018 by Rockchip Corp.  All rights reserved.
 *
 *****************************************************************************/
#ifndef DETECT_RK1808_H
#define DETECT_RK1808_H

#include <vector>
#include <fstream>
#include <iostream>
#include "opencv2/imgproc/imgproc.hpp"
#include "opencv2/highgui/highgui.hpp"
#include "rknn_runtime.h"
#include "libs/decrypt/include/DecryptModel.h"
#include "utils.h"

#define MAX_BOX 500
#define MAX_LABELS 15

using namespace cv;
using namespace std;

typedef struct _RECT {
    float left;
    float top;
    float right;
    float bottom;
    int angle;
} RECT, *PRECT;

struct Object
{
    RECT rect;
    int label;
    float prob;
};

struct BBox{
    int x1;
    int y1;
    int x2;
    int y2;
    int angle;
    int label;
    float prob;
};

static void printRKNNTensor(rknn_tensor_attr *attr);

float intersection_area(const Object *a, const Object *b);

void qsort_descent_inplace(Object* objects, int left, int right);

void qsort_descent_inplace(Object* objects, int size);

int nms_sorted_bboxes(Object * objects, int obj_num, int *picked, float nms_threshold, int angle_num = 20, float threshold_top = 15, float threshold_buttom = 15);
float rotate_intersection_area(const Object *aObj, const Object *bObj);

class DETECT
{
    public:
        bool init_model(const char *model_path, int angle_num = 0);
        int detect_model(cv::Mat img);
        int detect_model(char *data);
        int post_process(std::vector<BBox>& detect_outputs);
        int post_process_rotate(std::vector<BBox>& detect_outputs);
        std::vector<BBox> merge_result(std::vector<BBox>& detect_outputs, cv::Mat binary_img);
        bool release_model();
        void changeThreshold(float *threshold_prob, int in_select_idx=-1, int in_n_point_nums = 20);
        int getModelType();
        int getInputHeight() const;

    private:
        bool is_bad(BBox box, cv::Mat& mImg,int nPointNum);
        //  model param
        unsigned char *model;
        rknn_context ctx;
        rknn_input inputs[1]; // rknn_output outputs[io_num.n_input];
        rknn_output outputs[3]; // rknn_output outputs[io_num.n_output];
        rknn_input_output_num io_num;
        int ret;

        //  input param
        int input_width = 1024;
        int input_height = 192;
        int detect_category = 8;


        //  quantification param
        std::vector<float> out_scales;
        std::vector<uint32_t> out_zps;

        // NMS TH ( input from qt )
        float objThreshold[MAX_LABELS];

        // tradition TH
        int n_point_nums = 20;
        int select_idx = 13;


        //  post process param
        float confThreshold=0.1;
        float NMS_THRESH=0.35;
        float anchors[3][6] = {{10.0, 13.0, 16.0, 30.0, 33.0, 23.0}, {30.0, 61.0, 62.0, 45.0, 59.0, 119.0},{116.0, 90.0, 156.0, 198.0, 373.0, 326.0}};

        float roi_threshold_top = 15;
        float roi_threshold_buttom = 15;
        int angle_num_ = 20;
};

#endif

