#include "Seg_Reg.h"

using namespace SegmentationN;

SegmentationN::Seg_Reg::Seg_Reg(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig): Segmentation(model_path, mapConfig) {
    printf("Init Seg_Reg Model ...\n");
    if (m_Snpe == nullptr) return;
    
    m_nOutWidth = 512;
    m_nOutHeight = m_nInHeight / (m_nInWidth / m_nOutWidth);
    m_nOutSize = m_nOutHeight * m_nOutWidth;

    m_segMat = cv::Mat(m_nOutHeight, m_nOutWidth, CV_8UC1, cv::Scalar(0));
    m_regMat = cv::Mat(m_nOutHeight, m_nOutWidth, CV_8UC1, cv::Scalar(0));
    m_regThr = 0.1;
    std::cout << "segMat: " << m_segMat.size() << std::endl;
    std::cout << "regMat: " << m_regMat.size() << std::endl;

    printf("Seg_Reg model initializing successfully!\n");
    fflush(0);
}

SegmentationN::Seg_Reg::~Seg_Reg() {
    printf("Seg_Reg resources released\n");
    fflush(0);
}

cv::Mat SegmentationN::Seg_Reg::doPostProcessMat() {

    const char* segName = m_outTensors.at(0);
    const char* regName = m_outTensors.at(1);
    MyLayer segLayer = MyLayer(segName, m_OutputMap, m_ApplicationOutputBuffers);
    MyLayer regLayer = MyLayer(regName, m_OutputMap, m_ApplicationOutputBuffers);

    uint8_t* pRegData = m_regMat.data;
    uint8_t* pSegData = m_segMat.data;
    memset(pRegData, 0, m_nOutSize);
    memset(pSegData, 0, m_nOutSize);
    int index = 0;
    for (int x=0; x<m_nOutHeight; x++) {
        for (int y=0; y<m_nOutWidth; y++) {
            double segValue = segLayer.readFp32Data(index);
            double regValue = regLayer.readFp32Data(index);
            
            if (regValue > m_regThr) {
                pRegData[index] = m_nClasses;
            }
            pSegData[index] = (uint8_t)segValue;
            
            index++;
        }
    }

    return m_segMat;
}

void SegmentationN::Seg_Reg::setParam(SET_PARAM type, float const * const value, int size) {
    if (type == SET_PARAM::SEG_NCLASSES) {
        m_nClasses = (int)(value[0]);
        printf("set nClass to %d\n", m_nClasses);
    }
    else if (type == SET_PARAM::SEGREG_REGTHRESH) {
        m_regThr = *value;
        printf("set regThr to %f\n", m_regThr);
    }
    else {
        printf("Set value by %d not supported yet\n", static_cast<int>(type));
    }
}

const void* SegmentationN::Seg_Reg::getParam(GET_PARAM type) {
    if (type == GET_PARAM::SEGREG_REGMAT) {
        return static_cast<void*>(&m_regMat);
    }
    else if (type == GET_PARAM::SEG_NCLASS) {
        return &m_nClasses;
    }
    else if (type == GET_PARAM::SEG_OUTHEIGHT) {
        return &m_nOutHeight;
    }
    else if (type == GET_PARAM::SEG_OUTWIDTH) {
        return &m_nOutWidth;
    }
    else {
        printf("Get value by %d not supported yet\n", static_cast<int>(type));
        return nullptr;
    }
}