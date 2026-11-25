#include "Seg_Quan.h"

using namespace SegmentationN;

SegmentationN::Seg_Quan::Seg_Quan(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig): Segmentation(model_path, mapConfig) {
    printf("Init Seg_Quan Model ...\n");
    if (m_Snpe == nullptr) return;

    m_pQuanThresh = (float*)malloc(MAX_CLASSES_NUM*sizeof(float));
    for (int i=0; i<MAX_CLASSES_NUM; i++) {
        m_pQuanThresh[i] = 1;
    }
    
    printf("Seg_Quan model initializing successfully!\n");
    fflush(0);
}

SegmentationN::Seg_Quan::~Seg_Quan() {
    free(m_pQuanThresh);
    printf("Seg_Quan resources released\n");
    fflush(0);
}

cv::Mat SegmentationN::Seg_Quan::doPostProcessMat() {
    const char* name = m_outTensors.at(0);
    MyLayer layer(name, m_OutputMap, m_ApplicationOutputBuffers);
    uint8_t* pOutData = m_outMat.data;
    memset(pOutData, 0, m_nOutSize);
    int index = 0;
    for (int x=0; x<m_nOutHeight; x++) {
        for (int y=0; y<m_nOutWidth; y++) {
            int value = (int)layer.readFp32Data(index);
            double quanValue = layer.readFp32Data(index+m_nOutSize);
            if (quanValue > m_pQuanThresh[value]) {
                pOutData[index] = value;
            }
            index++;
        }
    }
    return m_outMat;
}

void SegmentationN::Seg_Quan::setParam(SET_PARAM type, float const * const value, int size) {
    if (type == SET_PARAM::SEG_NCLASSES) {
        m_nClasses = (int)(value[0]);
    }
    else if (type == SET_PARAM::SEGQUAN_QUANTHRESH) {
        memcpy(m_pQuanThresh, value, size);
    }
    else {
        printf("Set value by %d not supported yet\n", static_cast<int>(type));
    }
}