#ifndef UTIL_H
#define UTIL_H

#include <iostream>
#ifndef Q_OS_WIN
#include <opencv2/opencv.hpp>
#include <opencv2/core/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/highgui/highgui_c.h>

using namespace cv;

#include <string>
#include <fstream>
#include <time.h>
#include <vector>
#include "dirent.h"

using namespace std;

// 常规检测：x、y、w、h存储正框
// 旋转检测：x、y、w、h存储旋转框
// 实例分割：x、y、w、h存储旋转框，seg_box_x、seg_box_y、seg_box_w、seg_box_h存储正框
// 无论什么模型，上位机统一使用x、y、w、h作为剔除区域
struct DetectRes {
    int classes;
    float x;  // 中心点
    float y;
    float w;
    float h;
    float prob;
    int angle;
    int area;

    float* ptr_proto;  // 分割通道
    vector<cv::Point> polygon;  // 轮廓
    float seg_box_x;  // 中心点
    float seg_box_y;
    float seg_box_w;
    float seg_box_h;
};

cv::Mat GetImgData(char* p//½ÓÊÕÍ¼ÏñÊý×é
);
void GetEjData(cv::Mat inject_img,//Ê¶±ð½á¹û
    char EjData[], //Åç·§Êý¾Ý
    char* p//ÐÐºÅ
);
//È¡ÐÐºÅ
int GetImgRow(char* p//½ÓÊÕÍ¼ÏñÊý×é
);
void GetBigImg(const cv::Mat& line_img,//µ¥Î»´«ÊäÍ¼Ïñ
    cv::Mat big_img//ºÏ³ÉÍ¼Ïñ
);
cv::Mat ReadImg(const char* pic_path// Í¼ÏñÂ·¾¶
);
std::vector<std::string> Split(const std::string& s, //
    char delim//
);
//ÅúÁ¿¶ÁÈ¡Í¼Æ¬
//std::vector<std::string> GetFileNames(const std::string& file_path//Í¼ÏñËùÔÚÎÄ¼þ¼ÐÂ·¾¶
//);
int SvmTest(unsigned char pix[], //ÌØÕ÷ÏòÁ¿
    char class_num, //Àà±ðÊý
    int model_svm[][12], //Ä£ÐÍ²ÎÊý
    char class_label[]//±êÇ©
);
int LdaTest(unsigned char pix[], //ÌØÕ÷ÏòÁ¿
    char class_num, //Àà±ðÊý
    double model_svm[], //Ä£ÐÍ²ÎÊý
    char class_label[]//±êÇ©
);
void MyInfection(const cv::Mat& reg_img,  //»µµãÍ¼Ïñ
    const cv::Mat& bin_img, //¶þÖµ»¯Í¼Ïñ
    cv::Mat& des_img, //´«È¾ºó½á¹û
    int num   //´«È¾È¦Êý
);
void MyRegPure(const cv::Mat& reg_img, //Ê¶±ð½á¹ûÍ¼Ïñ
    const cv::Mat& bin_img, //¶þÖµ»¯Í¼Ïñ
    cv::Mat& out_img, int front_mid_h_, int purity_thre_   //½á¹û
);
//É«²î
void ColorSort(const cv::Mat& color_img, //Ô­Í¼
    int step1, int step2, int sel_thre, int sel_type,//É«²îãÐÖµ
    const cv::Mat& bin_img,//ÎïÁÏÍ¼
    cv::Mat& out_img//Êä³ö½á¹û
);
//Ê¶±ð½á¹û±ê¼Ç
void LabelColor(const cv::Mat& color_img,//Ê¶±ð½á¹û
    cv::Mat& out_img//±ê¼Ç½á¹û
);

void getAllFiles(string path, vector<string>& filenames, string fileType);

void getAllFiles(string path, vector<string>& filenames1, vector<string>& filenames2, string fileType);

void getAllFiles(string path, vector<string>& filenames1, vector<string>& filenames2, vector<string>& filenames3, vector<string>& filenames4, string fileType);

int read_files_in_dir(const char* p_dir_name, std::vector<std::string>& file_names);

int delete_dir(string path);

unsigned char* meyer_decrypted(std::string lr_model);

void save_prediction_results_by_txt(std::string file_name, std::vector<DetectRes> boxes);

#endif // !UTIL_H

#endif
