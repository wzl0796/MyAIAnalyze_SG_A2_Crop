#include "AI/DL/AIBase.h"

#include "doCustomProcess.h"
#include "dami_cp.h"
#include "zaliang_cp.h"
#include "chaguo_cp.h"
#include "myfv_cp.h"

// A2分析仪前处理
cv::Mat CP::doCustomPreProcess(cv::Mat& inputMat, structAlgRet &sAlgRet, AI_BASE *ai_model) {
    //cv::Mat outMat = cv::Mat(inputMat.rows, inputMat.cols,  CV_8UC1, cv::Scalar(0));
    return CP::KJY::findBestImg(inputMat, sAlgRet);
}

cv::Mat CP::doCustomPreProcess(cv::Mat& inputMat, cv::Mat& inputInfraMat, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice, AI_BASE *ai_model) {
    //cv::Mat outMat = cv::Mat(inputMat.rows, inputMat.cols,  CV_8UC1, cv::Scalar(0));
    printf("A2preprocess start ...\n");
    return CP::KJY::findBestImg(inputMat, inputInfraMat, sAlgRice, sAlgRetRice);

}

void CP::doCustomPostProcess(std::unordered_map<std::string, std::vector<std::string>>& mapConfig, void* data, AI_BASE *ai_model){
    std::vector<std::string> proTypeVec = mapConfig[CONFIG_K_CUSTOMPROCESS];
    if (proTypeVec.size() == 0) return;
    std::string proType = proTypeVec[0];
    
    if (ai_model->getOutputType() == OUT_TYPE::BOX) { // 检测
        if (proType.compare(DAMI_QUAN_LSRATE) == 0) {  // 大米选梗籼
            std::vector<BBox> *pVecBox = static_cast<std::vector<BBox>*>(data);
            CP::DaMi::quanLsRateFilter(mapConfig, *pVecBox);
            return;
        }
        else if (proType.compare(QUAN_LENGTH_COMPUTOR) == 0) { // 葵花量化，计算长短
            std::vector<BBox> *pVecBox = static_cast<std::vector<BBox>*>(data);
            CP::ZaLiang::updateQuanBoxLength(*pVecBox);
            return;
        }
        else if (proType.compare(CHAGUO_UPDATE_BUFFER_BOX) == 0) {
            std::vector<BBox> *pVecBox = static_cast<std::vector<BBox>*>(data);
            int img_height = ai_model->getModelInputHeight();
            int new_rows = *static_cast<const int*>(ai_model->getParam(GET_PARAM::IMG_NEWROWS));
            int cross_rows = *static_cast<const int*>(ai_model->getParam(GET_PARAM::IMG_CROSSROWS));
            CP::ChaGuo::updateBufferBox(*pVecBox, img_height, new_rows, cross_rows);
            return;
        }
    }
    else if (ai_model->getOutputType() == OUT_TYPE::MAT) {
        if (proType.compare(CHAGUO_UPDATE_SEGREG_MAT) == 0) {  // 分割+回归+FPGA 拼图方案
            int newRows = *static_cast<const int*>(ai_model->getParam(GET_PARAM::IMG_NEWROWS));
            int crossRows = *static_cast<const int*>(ai_model->getParam(GET_PARAM::IMG_CROSSROWS));
            int outHeight = *static_cast<const int*>(ai_model->getParam(GET_PARAM::SEG_OUTHEIGHT));
            int sampleRate = *static_cast<const int*>(ai_model->getParam(GET_PARAM::REG_SCALE_RATE));
            cv::Mat& segMat = *static_cast<cv::Mat*>(const_cast<void*>(data));
            cv::Mat& regMat = *static_cast<cv::Mat*>(const_cast<void*>(ai_model->getParam(GET_PARAM::SEGREG_REGMAT)));
            CP::ChaGuo::updateSegRegMat(segMat, regMat, outHeight, newRows, crossRows, sampleRate);
            return;
        }
    }
    // else if (ai_model->getOutputType() == OUT_TYPE::pVECBOXMAT) {
        
    // }
}

