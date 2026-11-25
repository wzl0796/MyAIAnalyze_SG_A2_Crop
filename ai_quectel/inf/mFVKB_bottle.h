
//#include "../AI.h"
//#include "../AI/DL/MyUtils.h"

#define Q_OS_UNIX

#ifndef Q_OS_WIN

#pragma once

#include <map>
#include "mFVKB_utils.h"

using namespace std;
using namespace cv;

class Infra {

private:
    int _m3_model_type; // 模型类型
    std::string _file_m3_material_path;  // 模型路径
    std::string _file_m3_bk_path;  // 背景模型路径
    enum enum_m3_model_type {
        GGP_LR = 1, GGP_MLP = 2, GGP_LR_MLP = 3, ZIWAI = 4
    };
    static const char CHANNEL_NUM_GGP = 12;  //光谱个数
    static const char CHANNEL_NUM_ZW = 6;  //光谱个数
    static const char HIDEN_NODE_NUM = 20; //MLP隐藏层节点数
    static const char MAX_HIDEN_NODE_NUM_BK = 20; //MLP隐藏层节点数
    int HIDEN_NODE_NUM_BK = 20; //MLP隐藏层节点数
    char CLASS_NUM;//类别数，需要与PlasticType一致
    int MODEL_NUM;//子模型个数
    const int UNKNOWN_PIXEL = 0; // bin_img上，标记未经过“物料vs背景”分类的像素点
    const int BK_PIXEL = 0; // bin_img上，标记背景点（0表示未经过分类）
    const int BOTTLE_PIXEL = 255; // bin_img上，标记物料点（0表示未经过分类）
    int class_label[100];//标签必须从1开始，0是留给背景的
    float lingmindu[100]; //像素级别的灵敏度，范围为0~1,1表示全选。注意这不是检测框级别的灵敏度。
    // 紫外
    enum enum_ziwai_class_type {
        ZIWAI_LH = 1, ZIWAI_YG, ZIWAI_ZC
    }; // 紫外标签顺序：老化、荧光、正常
    float _ziwai_lh_thr; // 老化像素占比超过lh_ratio，则为老化瓶
    std::unordered_map<std::string, std::vector<std::string>> m_mapConfig; // 存储配置文件键值对信息

//    readJsonData readjsondata;
//    json jsonData;
//    uint8_t* jsonData_buffer;

public:
    struct //模型参数结构体保存
    {
        double model[100][2 + CHANNEL_NUM_GGP + 1] = {0}; //区分物料点类别的逻辑回归模型参数
        double bk_model[CHANNEL_NUM_GGP + 2] = {0}; //区分背景与物料的逻辑回归模型参数
        double model_layer1[HIDEN_NODE_NUM][CHANNEL_NUM_GGP+1] = {0};
        double model_layer2[100][HIDEN_NODE_NUM+1] = {0};
        double bk_model_layer1[MAX_HIDEN_NODE_NUM_BK][CHANNEL_NUM_GGP+1] = {0};
        double bk_model_layer2[100][MAX_HIDEN_NODE_NUM_BK+1] = {0};
    } model_param;



//    explicit Infra(const std::string &folder_path, const char* config_path);
    explicit Infra(const std::string &fg_model_path, const std::string &bk_model_path, const char* config_path) ;

//    void set_m3_model_type_and_paths_from_files(const std::string &folder_path);
    void set_m3_model_type_and_paths_from_files(const std::string &fg_model_path, const std::string &bk_model_path);
    void load_models();
    // 模型参数导入

    void load_models_with_lr(std::string dir_m3_material_path, std::string dir_m3_bk_path);

    void load_models_with_mlp(std::string dir_m3_material_path, std::string dir_m3_bk_path);

    void load_models_with_lr_mlp(std::string dir_m3_material_path, std::string dir_m3_bk_path);

    void set_class_num_with_lr(int n_class_num);

    void set_class_num_with_mlp(int n_class_num);

    //模型分类实现大米
    void _MyRiceReg(const cv::Mat &ori_img1, const cv::Mat &ori_img2, //识别结果图像
                           int start_pix, int end_pix,//起始和终止相元
                           cv::Mat &bin_img, //二值化图像
                           cv::Mat &output_img,//
                           int *outputarea);

    //模型分类实现
//    std::vector<int> BottleReg(const cv::Mat &ori_img1, const cv::Mat &ori_img2, const cv::Mat &ori_img3, const cv::Mat &ori_img4, //原图
//                               int start_pix, int end_pix,//起始和终止相元
//                               float(&fpet_thr)[30], //PET对应各类别参数
//                               bool(&blabels)[30], //标签使能
//                               int ndel_area, //删除的小连通域
//                               int nrlh_thr, //弱老化阈值
//                               int nyg_thr, //荧光阈值
//                               cv::Mat &output_img, //后处理后的图像
//                               std::vector <DetectRes> &detect_boxes,
//                               int *outputarea,
//                               int *outputnum,
//                               int int_h=0,
//                               int int_w=0,
//                               const vector<float>& vector_pure_thr={0.}
//    );

    void ModelInfer_Rice(const cv::Mat &img1, const cv::Mat &img2,//识别结果图像
                                int start_pix, int end_pix,//起始和终止相元
                                const cv::Mat &bin_img, //二值化图像
                                cv::Mat &reg_img // 瓶身位置
    );

//    void ModelInfer_ZW(const cv::Mat &ori_img1, const cv::Mat &ori_img2, //原图
//                    int start_pix, int end_pix,//起始和终止相元
//                    cv::Mat &bin_img, //二值化图像
//                    cv::Mat &reg_img, // //像素识别结果图像
//                    std::vector <DetectRes> &detect_boxes
//    );

    //紫外需根据连通域二次扣背景处理
    void MyZWBinary(const cv::Mat &ori_img1, const cv::Mat &bin_img, cv::Mat &bw_img);
    void set_ziwai_lh_thr(float ziwai_lh_thr);

    void ModelInfer_LR(const cv::Mat &ori_img1, const cv::Mat &ori_img2, const cv::Mat &ori_img3, const cv::Mat &ori_img4, //原图
                       int start_pix, int end_pix,//起始和终止相元
                       cv::Mat &bin_img, //二值化图像
                       cv::Mat &reg_img, // //像素识别结果图像
                       std::vector <DetectRes> &detect_boxes
    );

    void ModelInfer_MLP(const cv::Mat &img1, const cv::Mat &img2, const cv::Mat &img3, const cv::Mat &img4,//识别结果图像
                        int start_pix, int end_pix,//起始和终止相元
                        cv::Mat &bin_img, //二值化图像
                        cv::Mat &reg_img, std::vector<DetectRes> &detect_boxes // 瓶身位置
    );
    void ModelInfer_LR_MLP(const cv::Mat &img1, const cv::Mat &img2, const cv::Mat &img3, const cv::Mat &img4,//识别结果图像
                           int start_pix, int end_pix,//起始和终止相元
                           cv::Mat &bin_img, //二值化图像
                           cv::Mat &reg_img, std::vector<DetectRes> &detect_boxes // 瓶身位置
    );
    //模型推理
    uchar PixPredict_LR(unsigned short pix[]);

    uchar PixPredict_MLP(unsigned short pix[]);

    uchar PixPredict_ZW(unsigned short pix[]);

    /*******************************************************
        *Function:   过纯度（以物料为中心过纯度）
        *Input:
        *            reg_img              输入需要过纯度的预测结果图(0为背景，类别从1开始)
        *            int_h，int_w         int_h为纯度窗口高度，int_w为纯度窗口宽度
        *            vector_int_thr       各类别纯度阈值
        *Output:
        *            out_img              过纯度结果图
    *******************************************************/
    void RegPure(cv::Mat &reg_img, cv::Mat &out_img, int int_h, int int_w, const std::vector<float>& vector_pure_thr);

    //模型后处理
    std::vector<int> PostProcessForRice(const cv::Mat &ori_img1,//原图
                                                cv::Mat &reg_img, //识别结果图像
                                                const cv::Mat &bin_img, //二值化图像
                                                cv::Mat &output_img,  //经过后处理的图像
                                                int *outputarea);

    //模型后处理
    std::vector<int> PostProcess(const cv::Mat &ori_img1,//原图
                                 cv::Mat &reg_img, //像素识别结果图像
                                 const cv::Mat &bin_img, //二值化图像
                                 float(&fpet_thr)[30], //PET对应各类别参数
                                 int ndel_area, //删除的小连通域
                                 int nrlh_thr, //弱老化阈值
                                 int nyg_thr, //荧光阈值
                                 cv::Mat &output_img, //后处理后的图像
                                 std::vector <DetectRes> &detect_boxes, //输出目标信息
                                 int *outputarea,
                                 int *outputnum);

    //统一深度与高光谱的标签顺序
    void shift_class_id(std::vector <DetectRes> &detect_boxes, std::vector<int> hyper_classes, int n_dl_classes);

    //用于旋转目标检测，将高光谱区域正框的灵敏度赋给可见区域斜框
    void update_probs(std::vector <DetectRes> &new_boxes, std::vector <DetectRes> old_boxes);

//    std::string getConfigJsonData(std::string& key);

//    void readJson(const char* config_path);


};

#endif

