#include "chaguo.h"

void ScreenCustom::ChaGuo::mergeSegRegFpga(cv::Mat& segMat, cv::Mat fpgaMat, cv::Mat regMat, int nBadPointNum, int nClass)
{
//    std::cout << "nBadPointNum = "<< nBadPointNum
//              << "nClass = " << nClass<< std::endl;
    cv::Mat tmpFpgaMat;
    cv::resize(fpgaMat, tmpFpgaMat, cv::Size(segMat.cols, segMat.rows));

    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hierarchy;
    //  **************** 找轮廓 *****************  //
    cv::findContours(regMat, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_NONE);
    if(contours.size()==0){
        return;
    }

    std::vector<std::vector<cv::Point>> fill_contours;
    for(int i=0; i<contours.size();i++){
        cv::Rect tmp_rect = cv::boundingRect(cv::Mat(contours[i]));
        tmp_rect.x *= 2;
        tmp_rect.y *= 2;
        tmp_rect.width *= 2;
        tmp_rect.height *= 2;
        //  **************** 判断矩形框坏点数 *****************  //
        int n_bad_points1 = cv::countNonZero(fpgaMat(tmp_rect));
        if(n_bad_points1 <= nBadPointNum){
            continue;
        }
        //  **************** 减去轮廓外的坏点数 *****************  //
        std::vector<std::vector<cv::Point>> tmp_fill_contours;
        tmp_fill_contours.push_back(contours[i]);
        cv::fillPoly(fpgaMat, tmp_fill_contours, cv::Scalar(0), 8, 0);
        int n_bad_points2 = cv::countNonZero(fpgaMat(tmp_rect));

//        if(n_bad_points1 - n_bad_points2 <= nBadPointNum){
//            continue;
//        }

        //  **************** 判断为坏的轮廓 *****************  //
        fill_contours.push_back(contours[i]);
    }

    cv::fillPoly(segMat, fill_contours, cv::Scalar(nClass), 8, 0);
    return;
}
