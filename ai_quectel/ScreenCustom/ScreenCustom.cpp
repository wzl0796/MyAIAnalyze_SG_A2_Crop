#include "ScreenCustom.h"
#include "common.h"
#include "chaguo.h"
#include "dami.h"
#include "myfvb1cm.h"
#include "myfva2.h"


ScreenCustomProcessor::ScreenCustomProcessor(AI_BASE* ai_base): m_pAiModel(ai_base) {
    int width = 1024;
    int height;
    if (m_pAiModel->getModelInputWidth() == 2048) {
        height = m_pAiModel->getModelInputHeight() / 2;
    }
    else {
        height = m_pAiModel->getModelInputHeight();
    }
    m_fpgaBdPntNumThr = 20;
    m_nInClasses = 1;
    m_fpgaMat = cv::Mat(height, width, CV_8UC1, cv::Scalar(0));
}

ScreenCustomProcessor::~ScreenCustomProcessor() {
    printf("ScreenCustomProcessor released\n");
}

// ---------------- FPGA -----------------------------
uint8_t* ScreenCustomProcessor::getFpgaDataPointer() {
    return m_fpgaMat.data;
}

void ScreenCustomProcessor::setFpgaMask(std::unordered_map<int, std::vector<int>>& map_inDetTradPair) {
    m_fpgaMapCls2Mask.clear();
    for(const auto& pair : map_inDetTradPair) {
        int n_tmpPairFirst = pair.first;
        std::vector<int> n_tmpPairSecond = pair.second;
        int8_t tmpMask = 0;
        for(int n_tmpBite : n_tmpPairSecond) {
            int n_tmp = 1;
            if (n_tmpBite >= 8) continue;
            tmpMask = tmpMask | (n_tmp <<  n_tmpBite);
        }

        std::pair<int, uint8_t> n_tmpPairResult = std::make_pair(n_tmpPairFirst, tmpMask);
        m_fpgaMapCls2Mask.insert(n_tmpPairResult);
    }
}

bool ScreenCustomProcessor::isFpgaBad(BBox& box, int8_t mask) {

    int x1, x2, y1, y2;
    if (m_pAiModel->getModelInputHeight() == 2048) {
        x1 = box.cx/2 - box.bw/4;
        y1 = box.cy/2 - box.bh/4;
        x2 = box.cx/2 + box.bw/4;
        y2 = box.cy/2 + box.bh/4;
    }
    else {
        x1 = box.cx - box.bw/2;
        y1 = box.cy - box.bh/2;
        x2 = box.cx + box.bw/2;
        y2 = box.cy + box.bh/2;
    }

    x1 = std::max(x1, 0);
    y1 = std::max(y1, 0);
    x2 = std::min(x2, m_fpgaMat.cols-1);
    y2 = std::min(y2, m_fpgaMat.rows-1);

    int n_resultPoints = 0;
    for(int row = y1; row < y2; row++) {
        for(int col = x1; col < x2; col++){
            if( (mask & m_fpgaMat.at<uint8_t>(row, col)) > 0){
                n_resultPoints++;
            }
        }
    }
    if (n_resultPoints > m_fpgaBdPntNumThr) {
        return true;
    }
    return false;
}

void ScreenCustomProcessor::mergeFpgaDetResult(std::vector<BBox>& vecBoxes) {
    if (vecBoxes.size() == 0 || m_fpgaMapCls2Mask.size() == 0)
        return;
    
    for (int i=vecBoxes.size()-1; i>=0; i--) {
        BBox& tBox = vecBoxes[i];
        int label = tBox.label + 1; // 上位机此处类别标签从1开始
        if (m_fpgaMapCls2Mask[label] > 0) {
            if (!isFpgaBad(tBox, m_fpgaMapCls2Mask[label])) {
                vecBoxes.erase(vecBoxes.begin() + i);
            }
        }
    }
}

void ScreenCustomProcessor::mergeFpgaSegRegResult(cv::Mat& segMat, cv::Mat& regMat) {
    ScreenCustom::ChaGuo::mergeSegRegFpga(segMat, m_fpgaMat, regMat, m_fpgaBdPntNumThr, m_nInClasses);
}

// ---------------- 选长短、宽窄、大小 -----------------------------
void ScreenCustomProcessor::filterBoxesByLength(std::vector<BBox>& vecBoxes, int lowerThr, int upperThr, std::vector<int> vecSelectCls) {
    for (int i=vecBoxes.size()-1; i>=0; i--) {
        int cls = vecBoxes[i].label;
        for (int c: vecSelectCls) {
            if (c == cls) {
                if (vecBoxes[i].ex_info[0] < lowerThr || vecBoxes[i].ex_info[0] > upperThr) {
                    vecBoxes.erase(vecBoxes.begin() + i);
                }
                break;
            }
        }
    }
}

void ScreenCustomProcessor::filterBoxesByWidth(std::vector<BBox>& vecBoxes, int lowerThr, int upperThr, std::vector<int> vecSelectCls) {
    for (int i=vecBoxes.size()-1; i>=0; i--) {
        int cls = vecBoxes[i].label;
        for (int c: vecSelectCls) {
            if (c == cls) {
                if (vecBoxes[i].ex_info[1] < lowerThr || vecBoxes[i].ex_info[1] > upperThr) {
                    vecBoxes.erase(vecBoxes.begin() + i);
                }
                break;
            }
        }
    }
}

// void ScreenCustomProcessor::filterBySize(void* p_predictData, int lower_thr, int upper_thr) {

// }

// // ---------------- 缩框、切边 -----------------------------
// void ScreenCustomProcessor::shrinkEjArea(void* p_predictData, float* value) {

// }

// ---------------- 大米选粳籼、整碎 -----------------------------
void ScreenCustomProcessor::filterBoxesForDami(std::vector<BBox>& vecBoxes, float whRateThr, float areaThr, std::string materialType) {
    ScreenCustom::DaMi::common_box_filter_by_wh_area(vecBoxes, whRateThr, areaThr, materialType);
}

// ---------------- MYFV ----------------------------------------
// ---------------- B1分析仪 -----------------------------
void ScreenCustomProcessor::filterBoxesForB1(cv::Mat& inputMat, std::vector<BBox>& vecBoxes, std::vector<BBox>& vecBYBoxes, float yellow_color_thr, float yellow_s_thr, B1_MATERIAL_TYPE material,
    std::vector <std::vector <float>>& m_LenData, int *result_np) {
    ScreenCustom::MyfvB1Cm::getB1AreaLength(inputMat, vecBoxes, vecBYBoxes, yellow_color_thr, yellow_s_thr, material, m_LenData, result_np);
}

void ScreenCustomProcessor::SimulationForB1(cv::Mat &input_img, cv::Mat &input_img_by, std::vector<BBox> &detect_outputs, B1_MATERIAL_TYPE material, cv::Mat &out_img, std::vector<cv::Mat> &vec_out_img, std::vector<int> &vec_label,
                                            float yellow_color_thr, float yellow_s_thr)
{
    ScreenCustom::MyfvB1Cm::getSimulatinResult(input_img, input_img_by, detect_outputs, material, out_img, vec_out_img, vec_label,
                                               yellow_color_thr, yellow_s_thr);
}

// ---------------- A2分析仪 -----------------------------
// A2分析仪稻谷分类结果处理
void ScreenCustomProcessor::filterForPaddyClsResult(const cv::Mat& paddyImage, std::vector<BBox> &vecBoxes, std::vector<BBox> detect_outputs, structAlgRetRice sAlgRetRice, struArithBrown sAlgRice, structAlgRet &sAlgRet){
    ScreenCustom::MyfvA2::getPaddyClsResult(paddyImage, vecBoxes, detect_outputs, sAlgRetRice, sAlgRice, sAlgRet);
}

void ScreenCustomProcessor::filterForDemesticPaddyClsResult(const cv::Mat& paddyImage, std::vector<BBox> detect_outputs, structAlgRetRice sAlgRetRice, struArithBrown sAlgRice, structAlgRet &sAlgRet){
    ScreenCustom::MyfvA2::getDomesticPaddyClsResult(paddyImage, detect_outputs, sAlgRetRice, sAlgRice, sAlgRet);
}

// A2分析仪稻谷品种分类结果处理
void ScreenCustomProcessor::filterForPaddyVarityResult(std::vector<BBox> &vecBoxes, structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet){
    ScreenCustom::MyfvA2::getPaddyVarityResult(vecBoxes, sAlgRetRice, sAlgRet);
}

// A2糙米稻谷分类后处理
int ScreenCustomProcessor::filterForA2BrownCls(cv::Mat& ori_img, std::vector<BBox> &vecBoxes,
                                               double fWhiteThr, double fWhiteRate,double fYellowThr, double yellowRate, int nBwsThr, bool bool_paddy,
                                               structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet) {
    //struArithRice sAlgRice;
    //structAlgRetRice sAlgRetRice;
    return ScreenCustom::MyfvA2::getBrownRiceClsResult(ori_img, vecBoxes, fWhiteThr, fWhiteRate, fYellowThr, yellowRate, nBwsThr,
                                                bool_paddy, sAlgRetRice, sAlgRet);
}

// A2碾米段后处理
int ScreenCustomProcessor::filterForA2RollongRice(cv::Mat& ori_img, std::vector<BBox> &vecBoxes, cv::Mat& segOutMat, struArithRice &sAlgRice, structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet){
    return ScreenCustom::MyfvA2::getRollongRiceResult(ori_img, vecBoxes, segOutMat, sAlgRice, sAlgRetRice, sAlgRet);
}

// A2品控室分类后处理
void ScreenCustomProcessor::filterForA2Cls(std::vector<BBox> &vecBoxes, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice) {
    //struArithRice sAlgRice;
    //structAlgRetRice sAlgRetRice;
    ScreenCustom::MyfvA2::getClsResult(vecBoxes, sAlgRice, sAlgRetRice);
}

// A2品控室分割后处理
void ScreenCustomProcessor::filterForA2Seg(cv::Mat& inputMat, cv::Mat& inputInfraMat, cv::Mat& segOutMat, std::vector<BBox> detect_outputs,
                                           const std::vector<cv::Mat>& vecMasks, const std::vector<BBox>& vecBoxes, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice) {
    ScreenCustom::MyfvA2::getSegResultMat(inputMat, inputInfraMat, segOutMat, detect_outputs, vecMasks, vecBoxes, sAlgRice, sAlgRetRice);
}
/*void ScreenCustomProcessor::filterForA2Seg(cv::Mat& inputMat, cv::Mat& inputInfraMat, cv::Mat& segOutMat, structAlgRetRice &sAlgRetRice) {
    ScreenCustom::MyfvA2::getSegResultMat(inputMat, inputInfraMat, segOutMat, sAlgRetRice);
}*/

// A2分析仪计算亨特白度
float ScreenCustomProcessor::ClsHTGray(Mat RGB_img, structAlgRetRice &sAlgRetRice, double &fNGray, int angle){
    return ScreenCustom::MyfvA2::getHTGrayFast(RGB_img, sAlgRetRice, fNGray, angle);
}

// 通用分类模型接口
int ScreenCustomProcessor::filterForA3GetGenericClsResult(std::vector<BBox> &vecBoxes){
    return ScreenCustom::MyfvA2::getGenericClsResult(vecBoxes);
}

// A3杂粮发白程度量化值
double ScreenCustomProcessor::myAnalyzeWhitening(const cv::Mat& rgbImage,
                                                 const cv::Mat& bwImg,
                                                 bool inputIsRgb = true){
    return ScreenCustom::MyfvA2::AnalyzeWhitening(rgbImage, bwImg, true);
}


