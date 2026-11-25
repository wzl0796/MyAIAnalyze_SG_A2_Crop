#include "Reg.h"

using namespace SegmentationN;

SegmentationN::Reg::Reg(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig): Segmentation(model_path, mapConfig) {
    printf("Init Reg Model ...\n");
    if (m_Snpe == nullptr) return;
    
    m_nOutWidth = 512;
    m_nSampleRate = m_nInWidth / m_nOutWidth;
    m_nOutHeight = m_nInHeight / m_nSampleRate;
    m_nOutSize = m_nOutHeight * m_nOutWidth;

    std::cout << "input shape: " << m_nInHeight<<"  "<<m_nOutWidth<< std::endl;

    m_regMat = cv::Mat(m_nOutHeight, m_nOutWidth, CV_8UC1, cv::Scalar(0));
    m_regThr = 0.2;

    printf("Reg model initializing successfully!\n");
    fflush(0);
}

SegmentationN::Reg::~Reg() {
    printf("Reg resources released\n");
    fflush(0);
}

cv::Mat SegmentationN::Reg::doPostProcessMat() {
    int nRegNodeIdx = 1;
    if(m_outTensors.size()==0){
        nRegNodeIdx = 0;
    }
    const char* regName = m_outTensors.at(nRegNodeIdx);
    MyLayer regLayer = MyLayer(regName, m_OutputMap, m_ApplicationOutputBuffers);

    uint8_t* pRegData = m_regMat.data;
    memset(pRegData, 0, m_nOutSize);
    int index = 0;
    for (int x=0; x<m_nOutHeight; x++) {
        for (int y=0; y<m_nOutWidth; y++) {
            double regValue = regLayer.readFp32Data(index);
            if (regValue > m_regThr) {
                pRegData[index] = m_nClasses;
            }

            index++;
        }
    }
    return m_regMat;
}

void SegmentationN::Reg::setParam(SET_PARAM type, float const * const value, int size) {
    
    if (type == SET_PARAM::SEGREG_REGTHRESH) {
        m_regThr = *value;
        printf("set regThr to %f\n", m_regThr);
    }
    else if (type == SET_PARAM::IMG_CROSSROWS) {
        m_nCrossRows = static_cast<int>(*value);
        printf("Set cross rows successfull %d\n", m_nCrossRows);
    }
    else if (type == SET_PARAM::IMG_NEWROWS) {
        m_nNewRows = static_cast<int>(*value);
        printf("Set new rows successfull %d \n", m_nNewRows);
    }
    else {
        SegmentationN::Segmentation::setParam(type, value, size);
    }
}

const void* SegmentationN::Reg::getParam(GET_PARAM type) {

    if (type == GET_PARAM::SEG_OUTHEIGHT) {
        return &m_nOutHeight;
    }
    else if (type == GET_PARAM::SEG_OUTWIDTH) {
        return &m_nOutWidth;
    }
    else if (type == GET_PARAM::IMG_NEWROWS) {
        return &m_nNewRows;
    }
    else if (type == GET_PARAM::IMG_CROSSROWS) {
        return &m_nCrossRows;
    }
    else if (type == GET_PARAM::REG_SCALE_RATE) {
        return &m_nSampleRate;
    }
    else if (type == GET_PARAM::SEGREG_REGMAT) {
        return static_cast<void*>(&m_regMat);
    }
    return SegmentationN::Segmentation::getParam(type);
}