#include "AI.h"

namespace ScreenCustom {
    namespace MyfvB1Cm {

        /*******************************************************
        *Function:   B1分析仪糙米段检测结果处理
        *Input:
        *            inputMat            输入的rgb图
        *            vecBoxes            输入检测的结果结构体
        *            by_bbox             输入爆腰检测的结果结构体
        *            yellow_color_thr    输入黄米颜色阈值
        *            yellow_s_thr        输入黄米面积阈值
        *            material            糙米段：MATERIAL_BROWN；抛光色选段：MATERIAL_RICE
        *Output:
        *            result_np           result_np中0是整米总面积，1-8是dg,zt,zh,zl,st,sh,sl,zz，
        *                                9是整米总长度，10是碎米总面积，11是碎米总长度, 12是整米总粒数，13是爆腰米总数
        *            m_LenData           m_LenData[0]存储整米长度；m_LenData[1]存储碎米长度    
        *Modify:[ADD] BY 02622(zsc) 2023/10/09
        *******************************************************/
        void getB1AreaLength(cv::Mat& inputMat, std::vector<BBox>& vecBoxes, std::vector<BBox>& by_bbox, float yellow_color_thr, float yellow_s_thr, B1_MATERIAL_TYPE material,
            std::vector <std::vector <float>>& m_LenData, int *result_np);

        void getSimulatinResult(cv::Mat input_img, cv::Mat &input_img_by, std::vector<BBox> &detect_outputs, B1_MATERIAL_TYPE material, cv::Mat &out_img, std::vector<cv::Mat> &vec_out_img, std::vector<int> &vec_label,
                                float yellow_color_thr, float yellow_s_thr);

        void getRice(cv::Mat& image, int x, int y, cv::Mat& outimg, bool bBy=false);

        /*******************************************************
        *Function:   保留最大连通域
        *Input:
        *            ori_img              输入的二值图像(0, 255两个值)
        *            int_row,int_col      输入图像的行列
        *Output:
        *            out_img              最大连通域图像
        *Modify:     BY ZhuShangcheng 2023/06/07
        *******************************************************/
        void RetainMaxConnectted(cv::Mat &ori_img, int nrow, int ncol, cv::Mat &out_img);

        void IsYellowRice(cv::Mat inputMat, std::vector<BBox> &bbox, float yellow_color_thr, float yellow_s_thr);
    }
}
