#include "Segmentation.h"

using namespace SegmentationN;

SegmentationN::Segmentation::Segmentation(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig): AI_BASE(model_path, mapConfig) {
    printf("Init Segmentation Model ...\n");
    if (m_Snpe == nullptr) return;
    
    m_nOutHeight = m_nInHeight;
    m_nOutWidth = m_nInWidth;
    m_nOutSize = m_nOutHeight * m_nOutWidth;

    m_outMat = cv::Mat(m_nOutHeight, m_nOutWidth, CV_8UC1, cv::Scalar(0));

    m_nClasses = 1;

    printf("Segmentation model initializing successfully!\n");
    fflush(0);
}

SegmentationN::Segmentation::~Segmentation() {
    printf("Segmentation resources released\n");
    fflush(0);
}

OUT_TYPE SegmentationN::Segmentation::getOutputType() {
    return OUT_TYPE::MAT;
}

cv::Mat SegmentationN::Segmentation::doPostProcessMat() {
    const char* name = m_outTensors.at(0);
    MyLayer layer(name, m_OutputMap, m_ApplicationOutputBuffers);
    uint8_t* pOutData = m_outMat.data;
    memset(pOutData, 0, m_nOutSize);
    int index = 0;
 
    printf("m_nOutWidth: %d m_nOutHeight: %d\n", m_nOutWidth, m_nOutHeight);

    for (int x=0; x<m_nOutHeight; x++) {
        for (int y=0; y<m_nOutWidth; y++) {
            double value = layer.readFp32Data(index);
            pOutData[index] = (int)value;
            index++;
        }
    }
    return m_outMat;
}

void SegmentationN::Segmentation::setParam(SET_PARAM type, float const * const value, int size) {
    if (type == SET_PARAM::SEG_NCLASSES) {
        m_nClasses = (int)(value[0]);
    }
    else {
        printf("Set value by %d not supported yet\n", static_cast<int>(type));
    }
}

const void* SegmentationN::Segmentation::getParam(GET_PARAM type) {
    if (type == GET_PARAM::SEG_NCLASS) {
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
