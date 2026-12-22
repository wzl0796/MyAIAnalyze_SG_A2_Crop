#ifndef _H_SCREEN_CUSTOM
#define _H_SCREEN_CUSTOM

#include "AI.h"
#include "../AI/DL/AIBase.h"

// namespace ScreenCustom {

/**
 * 为方便资源管理，为较为通用的屏幕定制功能进行封装，并通过Agent进行调用
 * 一般不实现具体功能，仅进行API的整合封装，具体实现由不同产线对应的CPP进行实现
**/
class ScreenCustomProcessor {
public:
    ScreenCustomProcessor(AI_BASE* ai_base);
    ~ScreenCustomProcessor();

    // FPGA
    uint8_t* getFpgaDataPointer();
    void setFpgaMask(std::unordered_map<int, std::vector<int>>& map_inDetTradPair);
    void setFpgaBdPointsThr(int value){m_fpgaBdPntNumThr=value;};
    void setFpgaNClasses(int value){m_nInClasses=value;};
    void mergeFpgaDetResult(std::vector<BBox>& vecBoxes);
    void mergeFpgaSegRegResult(cv::Mat& segMat, cv::Mat& regMat);

    // 选长短、宽窄、大小
    void filterBoxesByLength(std::vector<BBox>& vecBoxes, int lowerThr, int upperThr, std::vector<int> vecSelectCls);
    void filterBoxesByWidth(std::vector<BBox>& vecBoxes, int lowerThr, int upperThr, std::vector<int> vecSelectCls);
    // void filterBySize(void* p_predictData, int lowerThr, int upperThr, std::vector<int> vecSelectCls);

    // // 缩框、切边
    // void shrinkEjArea(void* p_predictData, float* value);

    // 大米选粳籼、整碎
    void filterBoxesForDami(std::vector<BBox>& vecBoxes, float whRateThr, float areaThr, std::string materialType);

    // ---------------- B1分析仪 -----------------------------
    void filterBoxesForB1(cv::Mat& inputMat, std::vector<BBox>& vecBoxes, std::vector<BBox>& vecBYBoxes, float yellow_color_thr, float yellow_s_thr, B1_MATERIAL_TYPE material,
        std::vector <std::vector <float>>& m_LenData, int *result_np);

    // B1分析仪仿真
    void SimulationForB1(cv::Mat &input_img, cv::Mat &input_img_by, std::vector<BBox> &detect_outputs, B1_MATERIAL_TYPE material, cv::Mat &out_img, std::vector<cv::Mat> &vec_out_img, std::vector<int> &vec_label,
                         float yellow_color_thr, float yellow_s_thr);

    // ---------------- A2分析仪 -----------------------------
    // A2分析仪稻谷分类结果处理
    void filterForPaddyClsResult(const cv::Mat& paddyImage, std::vector<BBox> &vecBoxes, std::vector<BBox> detect_outputs, structAlgRetRice sAlgRetRice, struArithBrown sAlgRice, structAlgRet &sAlgRet);

    // A2分析仪国内稻谷分类结果处理
    void filterForDemesticPaddyClsResult(const cv::Mat& paddyImage, std::vector<BBox> detect_outputs, structAlgRetRice sAlgRetRice, struArithBrown sAlgRice, structAlgRet &sAlgRet);

    // A2分析仪稻谷品种分类结果处理
    void filterForPaddyVarityResult(std::vector<BBox> &vecBoxes, structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet);

    // A2糙米稻谷分类后处理
    int filterForA2BrownCls(cv::Mat& ori_img, std::vector<BBox> &vecBoxes, double fWhiteThr, double fWhiteRate,
                            double fYellowThr, double yellowRate, int nBwsThr, bool bool_paddy, structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet);

    // A2碾米段后处理
    int filterForA2RollongRice(cv::Mat& ori_img, std::vector<BBox> &vecBoxes, cv::Mat& segOutMat, struArithRice &sAlgRice,
                               structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet);

    // A2品控室分类后处理
    void filterForA2Cls(std::vector<BBox> &vecBoxes, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice);

    // A2品控室分割后处理
    void filterForA2Seg(cv::Mat& inputMat, cv::Mat& inputInfraMat, cv::Mat& segOutMat, std::vector<BBox> detect_outputs,
                        const std::vector<cv::Mat>& vecMasks, const std::vector<BBox>& vecBoxes, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice);
    //void filterForA2Seg(cv::Mat& inputMat, cv::Mat& inputInfraMat, cv::Mat& segOutMat);

    // A2分析仪计算亨特白度
    float ClsHTGray(Mat RGB_img, structAlgRetRice &sAlgRetRice, double &fNGray, int angle);

    // 通用分类模型接口
    int filterForA3GetGenericClsResult(std::vector<BBox> &vecBoxes);

    // A3杂粮发白程度量化值
    double myAnalyzeWhitening(const cv::Mat& rgbImage, const cv::Mat& bwImg,
                              bool inputIsRgb = true);

private: // func
    bool isFpgaBad(BBox& box, int8_t mask);

private: // var
    AI_BASE* m_pAiModel;

    // FPGA 
    int m_nInClasses;
    cv::Mat m_fpgaMat;
    int m_fpgaBdPntNumThr;
    std::unordered_map<int, int8_t> m_fpgaMapCls2Mask;
};


// }
#endif
