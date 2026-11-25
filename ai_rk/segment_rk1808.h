/****************************************************************************
 *
 *    Copyright (c) 2017 - 2018 by Rockchip Corp.  All rights reserved.
 *
 *****************************************************************************/
#ifndef SEGMENT_RK1808_H
#define SEGMENT_RK1808_H

#include <vector>

#include "opencv2/imgproc/imgproc.hpp"
#include "opencv2/highgui/highgui.hpp"
#include "libs/decrypt/include/DecryptModel.h"
#include "rknn_runtime.h"
#include "utils.h"

#define ARITH_MAX 15

using namespace cv;
using namespace std;

static void printRKNNTensor(rknn_tensor_attr *attr);

class SEGMENT
{
	public:
        bool init_model(const char *model_path);   //  模型初始化
        int run_model(cv::Mat img);                //  模型推理
        int run_model(char *data);
        cv::Mat run_post_process();                //  分割后处理
        cv::Mat run_post_process(char *data);
        cv::Mat post_process_regress();            //  回归后处理

        bool run_post_process_LJ(char *data, uchar *resultPtr, int edageCut);

        bool release_model();                       //  模型释放
        int getModelType();
        int getInputHeight();
        void changeLabelEn(int nIndex, bool label_en);     //set label en
        void changeLabelDilate(int nIndex, bool bEn, int nVal=0);

        void changeThreshold(float in_regress_th, int in_n_point_nums, int combinedId);  //  传入参数（回归阈值、交叠点个数, 回归处理标签序号）
        cv::Mat merge_result(cv::Mat &out_seg, cv::Mat &out_reg, cv::Mat binary);  //  回归结果和FPGA结果融合

        cv::Mat handle_daiGan(cv::Mat &out_seg);
        cv::Mat result_dilate(cv::Mat &out_seg);
   private:
        cv::Mat post_process();
        cv::Mat post_process_multi();
        cv::Mat post_process_multi(char *data);

	private:
		//  model param
		unsigned char *model;
		rknn_context ctx;
		rknn_input inputs[1]; // rknn_output outputs[io_num.n_input];
        rknn_output outputs[2]; // rknn_output outputs[io_num.n_output];
		rknn_input_output_num io_num;
		int ret;

		//  input param
		int in_width = 1024;
		int in_height = 192;
		int out_width = 512;
		int out_height = 96;
        //int out_labelCount = 3;

        //  regress parameter
        float regress_th = 0.2;

        //  merge result parameter
        int n_point_nums = 2000;

		//  quantification param
		bool multi_flag=false;
		std::vector<float> out_scales;
		std::vector<uint32_t> out_zps;

        // label en
        bool label_en_[ARITH_MAX];
        int m_nRegId = 4;

        // dilate id vector
        bool m_label_dilate_[ARITH_MAX];
        int m_dilateVal=0;
};






#endif

