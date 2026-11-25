#ifndef _H_KJY_CP
#define _H_KJY_CP
#include "AI.h"

using namespace cv;
using namespace std;

namespace CP {
namespace KJY {

    /*******************************************************
    *Function:   获取最佳角度图像
    *Input:
    *            oriMat              输入原RGB图像
    *Output:
    *            bwMat               输出的二值图像
    *            singleMat           输出最佳角度对应的图像
    *Modify:[ADD] BY ZSC 2023/12/27
    *******************************************************/
    cv::Mat findBestImg(cv::Mat& oriMat, structAlgRet &sAlgRet);

    /*******************************************************
    *Function:   获取最佳角度图像
    *Input:
    *            oriMat              输入原RGB图像
    *            inputInfraMat       输入原N图像
    *Output:
    *            bwMat               输出的二值图像
    *            singleMat           输出rgb最佳角度对应的图像
    *            segInputMat         输出rgb和N最佳角度对应的图像
    *Modify:[ADD] BY ZSC 2023/12/27
    *******************************************************/
    cv::Mat findBestImg(cv::Mat& oriMat, cv::Mat InfraMat, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice);

    //二值化
    void MyBinary(Mat &oriMat, Mat &bwMat, int nrow, int ncol);

    /*******************************************************
    *Function:   裁剪三个128*128的图像
    *Input:
    *            mat_ori_img       输入源图像
    *Output:
    *            mat_img1    输出裁剪后的128*128图像
    *            mat_img2    输出裁剪后的128*128图像
    *            mat_img3    输出裁剪后的128*128图像
    *            int_area1   输出对应图像内米粒面积
    *            int_area2   输出对应图像内米粒面积
    *            int_area3   输出对应图像内米粒面积
    *Modify:[ADD] BY ZSC 2019/08/31
    *******************************************************/
    void CutImageNew(Mat &oriImg, Mat &img1, Mat &img2, Mat &img3, int &nArea1, int &nArea2, int &nArea3, vector<Point> &contours1, vector<Point> &contours2, vector<Point> &contours3);

    double calWHRateNew(int int_area1, int int_area2, int int_area3, vector<Point> contours1, vector<Point> contours2, vector<Point> contours3, int int_row, int int_col, double &fMaxLength, double &fMaxWidth, double &fMinWidth, double &double_h1, double &double_h2, double &double_h3, int &int_label);

    double CalWHRate(Mat &bImg1, Mat &bImg2, Mat &bImg3, int int_row, int int_col, double &fMaxLength, double &fMaxWidth, double &fMinWidth, double &double_h1, double &double_h2, double &double_h3, int &int_label);

    //红外分时复原
    void MyTimeShare(Mat &nImg, Mat &bwImg, Mat &img1, Mat &img2, Mat &img3, Mat &outImg, int nrow, int ncol);

    //红外分时图片裁剪
    void MyTimeSharePic(Mat oriImg, Mat bwImg, Mat &outImg, int nrow, int ncol);

    //保留最大连通域
    void RetainMat(Mat &img1, bool &multi_flag);

    /*******************************************************
    *Function:   糙米稻谷图像裁剪（256TO128）
    *Input:
    *            ori_img              输入RGB图像（256*768）
    *            infra_img            输入N图像（256*768）
    *            bw_img               输入二值图像（256*768）
    *Output:
    *            out_img1             输出结果图像（128*384）
    *            out_img2             输出结果图像（128*384）
    *Modify:[ADD] BY ZSC(02622) 2023/09/05
    *******************************************************/
    void MyImgCut(Mat ori_img, Mat infra_img, Mat bw_img, Mat &out_rgbimg, Mat &out_nimg);

} // namespace KJY
} // namespace CP



#endif
