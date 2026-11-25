#include "Detection.h"

using namespace DetectionN;

DetectionN::Detection::Detection(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig): AI_BASE(model_path, mapConfig) {
    printf("Init Detection Model ...\n");
    if (m_Snpe == nullptr) return;

    int nOutNodes = m_outTensors.size();
    int nAnchors = m_mapConfig[CONFIG_K_DET_ANCHORS].size() / nOutNodes / 2;
    if (nAnchors == 0) { // 设置默认值
        printf("Use default anchors\n");
        m_vecStrides.push_back(8);
        m_vecStrides.push_back(16);
        m_vecStrides.push_back(32);
        m_vVecAnchors.emplace_back(std::vector<int>{10, 13, 16, 30, 33, 23});
        m_vVecAnchors.emplace_back(std::vector<int>{30, 61, 62, 45, 59, 119});
        m_vVecAnchors.emplace_back(std::vector<int>{116, 90, 156, 198, 373, 326});
        m_nClasses = m_ApplicationOutputBuffers.at(m_outTensors.at(0)).size() / (m_nInHeight / 8) / (m_nInWidth / 8) / 3 - 5;
        if (m_nClasses <= 0 || m_nClasses > MAX_CLASSES_NUM) {
            printf("Failed to compute nClass (%d)!\n", m_nClasses);
            // releaseSNPE();
            // return;
        }
        else {
            printf("nClasses: %d\n", m_nClasses);
        }
    }
    else { // 解析Anchor，计算nClass
        printf("Use anchors from config\n");
        float fNClasses = 0.0;
        int stride = m_nInHeight < 100? 2 : 4; // 履带机stride从8开始， 通道机从4开始
        while (fNClasses <=0 || fNClasses > MAX_CLASSES_NUM || fNClasses != (int)fNClasses) {
            stride <<= 1;
            fNClasses = m_ApplicationOutputBuffers.at(m_outTensors.at(0)).size() / (m_nInHeight / stride) / (m_nInWidth / stride) / nAnchors - 5;
            if (stride > 32) {
                printf("Failed to compute nClass (%d)!\n", (int)fNClasses);
                // releaseSNPE();
                // return;
            }
        }
        m_nClasses = (int)fNClasses;
        printf("nClasses: %d\n", m_nClasses);

        std::vector<std::string>& s_anchors = m_mapConfig[CONFIG_K_DET_ANCHORS];
        for (int i=0; i<nOutNodes; i++) {
            std::vector<int> vecAnchors;
            for (int a=0; a<nAnchors; a++) {
                vecAnchors.push_back(atoi(s_anchors[2*nAnchors*i+a*2].c_str()));
                vecAnchors.push_back(atoi(s_anchors[2*nAnchors*i+a*2+1].c_str()));
            }
            printf("Anchors: ");
            m_vVecAnchors.emplace_back(vecAnchors);
            for (auto ahr: vecAnchors) printf("%d ", ahr);
            m_vecStrides.push_back(stride<<i);
            printf("\nStride: %d\n", stride<<i);
        }
    }

    m_IOUThresh = 0.4;
    m_pThresholds = (float*)malloc(m_nClasses*sizeof(float));
    m_pBoxShrinkRatio = (float*)malloc(m_nClasses*sizeof(float));
    m_pGroup = (int*)malloc(m_nClasses*sizeof(int));
    m_BoxesPerGroup.resize(m_nClasses);
    for (int i=0; i<m_nClasses; i++) {
        m_pThresholds[i] = 0.1;
        m_pBoxShrinkRatio[i] = 1.0;
        m_pGroup[i] = i;
        //std::cout<<"m_pGroup = "<<m_pGroup[i]<<std::endl;
    }

    m_bUseFastPP = false;
    if (mapConfig[CONFIG_K_FASTPOSTPROCESS].size() > 0) {
        if (mapConfig[CONFIG_K_FASTPOSTPROCESS][0].compare(CONFIG_OPTION_YES) == 0) {
            printf("Use faster post process\n");
            m_bUseFastPP = true;
            m_pConfBuffer = (float*)malloc(BUFFER_X*BUFFER_Y*BUFFER_C*sizeof(float));
            printf("Max conf buff size: %dx%dx%d\n", BUFFER_X, BUFFER_Y, BUFFER_C);
            memset(m_pConfBuffer, 0, BUFFER_X*BUFFER_Y*BUFFER_C);
            m_vecIndexSaver.resize(1000);
        }
    }

    m_bUseInputBuffer = false;
    if (mapConfig[CONFIG_K_INPUTBUFFER].size() > 0) {
        if (mapConfig[CONFIG_K_INPUTBUFFER][0].compare(CONFIG_OPTION_YES) == 0) {
            printf("Use input buffer\n");
            m_bUseInputBuffer = true;
            m_nReadBufIndex = 0;
            int singleBufSize = m_nInHeight * m_nInWidth * m_nInDepth;
            for (int i=0; i<MAX_NEWDATA_BUFFER_NUM; i++) {
                m_pNewDataBuffer[i] = (uint8_t*)malloc(singleBufSize*sizeof(uint8_t));
                memset(m_pNewDataBuffer[i], 0, singleBufSize);
            }
            m_nNewRows = 0;
            m_nCrossRows = 0;
        }
    }

    printf("Detection model initializing successfully!\n");
    fflush(0);
}

DetectionN::Detection::~Detection(){
    if (m_pThresholds != nullptr) {
        free(m_pThresholds);
        m_pThresholds = nullptr;
    }
    if (m_pBoxShrinkRatio != nullptr) {
        free(m_pBoxShrinkRatio);
        m_pBoxShrinkRatio = nullptr;
    }
    if (m_pGroup != nullptr) {
        free(m_pGroup);
        m_pGroup = nullptr;
    }
    if (m_bUseFastPP) {
        free(m_pConfBuffer);
    }
    if (m_bUseInputBuffer) {
        for (int i=0; i<MAX_NEWDATA_BUFFER_NUM; i++) {
            free(m_pNewDataBuffer[i]);
        }
    }
    printf("Detction resources released\n");
    fflush(0);
}

OUT_TYPE DetectionN::Detection::getOutputType() {
    return OUT_TYPE::BOX;
}

bool DetectionN::Detection::doInference() {

    if (m_bUseInputBuffer) {
        if (m_nNewRows == 0 && m_nCrossRows == 0) return false;
        
        int bias = m_nCrossRows * m_nInWidth * m_nInDepth;
        int newDataSize = m_nNewRows * m_nInWidth * m_nInDepth;
        memcpy(m_pNewDataBuffer[m_nReadBufIndex], m_pInputData+bias, newDataSize);

        int N = m_nInHeight % m_nNewRows == 0 ? m_nInHeight / m_nNewRows : m_nInHeight / m_nNewRows + 1;
        int firstRawRows = m_nInHeight - m_nNewRows * (N - 1);
        int firstAvailSize = firstRawRows * m_nInWidth * m_nInDepth;
        uint8_t* p_firstData = m_pNewDataBuffer[(m_nReadBufIndex-N+1+MAX_NEWDATA_BUFFER_NUM)%MAX_NEWDATA_BUFFER_NUM];
        p_firstData += newDataSize - firstAvailSize;

        memcpy(m_pInputData, p_firstData, firstAvailSize);
        for (int i=1; i<N; i++) {
            memcpy( &m_pInputData[firstAvailSize+(i-1)*newDataSize], \
                    m_pNewDataBuffer[(m_nReadBufIndex-N+1+i+MAX_NEWDATA_BUFFER_NUM)%MAX_NEWDATA_BUFFER_NUM], \
                    newDataSize);
        }
        
        m_nReadBufIndex = (m_nReadBufIndex + 1) % MAX_NEWDATA_BUFFER_NUM;
    }

    bool rst = m_Snpe->execute(m_InputMap, m_OutputMap);
    if (!rst) {
        std::cerr << "ERROR: failed in forward !" << std::endl;
    }

    return rst;
}

void DetectionN::Detection::doPostProcessBox(std::vector<BBox> &vecBoxes) { //主要负责后处理逻辑，不涉及具体细节
    
    vecBoxes.clear();
    for (int c=0; c<m_nClasses; c++) {
        m_BoxesPerGroup[c].clear();
    }
    if (m_bUseFastPP) {
        for (int i: m_vecIndexSaver) {
            m_pConfBuffer[i] = 0.0f;
        }
        m_vecIndexSaver.clear();
    }

    for(int i=0; i < m_outTensors.size(); i++) {
        const char* name = m_outTensors.at(i);
        MyLayer layer(name, m_OutputMap, m_ApplicationOutputBuffers);
        if (m_bUseFastPP) {
            getFilteredCandidateBoxes(layer, i);
        }
        else {
            getCandidateBoxes(layer, i);
        }
    }

    for (int c=0; c<m_nClasses; c++) {
        NMS(vecBoxes, m_BoxesPerGroup[c]);
    }

    // if (m_bUseInputBuffer) {
    //     int inputImgHeight = m_nNewRows + m_nCrossRows;
    //     int extraImgHeight = m_nInHeight - inputImgHeight;

    //     for (int i=vecBoxes.size()-1; i>=0; i--) {
    //         BBox& box = vecBoxes[i];
    //         int y_bottom = box.cy + box.bh/2;
    //         int y_top = box.cy - box.bh/2;
    //         if (y_bottom <= extraImgHeight) {
    //             vecBoxes.erase(vecBoxes.begin()+i);
    //         }
    //         else if (y_top < extraImgHeight) {
    //             box.bh = y_bottom - extraImgHeight;
    //             box.cy = box.bh / 2;
    //         }
    //         else {
    //             box.cy -= extraImgHeight;
    //         }
    //     }
    // }
}

void DetectionN::Detection::getCandidateBoxes(MyLayer& layer, int outIndex) {
    const int stride = m_vecStrides[outIndex];
    const int num_grid_x = (m_nInWidth + stride - 1) / stride;
    const int num_grid_y = (m_nInHeight + stride - 1) / stride;

    int step = 5 + m_nClasses;
    int index = 0;
    BBox tmpBox;
    memset(&tmpBox, 0, sizeof(BBox));
    uint8_t* pSrcData = layer.getQDataPointer();
    int nAnchors = m_vVecAnchors[outIndex].size()/2;
    for (int y=0; y<num_grid_y; y++) {
        for (int x=0; x<num_grid_x; x++) {
            for (int a=0; a<nAnchors; a++) {
                double conf = layer.qint8ToFp32(pSrcData[index+4]);
                if (conf > INV_SIGMOID_01) {
                    uint8_t* pClass = &pSrcData[index+5];
                    auto pMax = std::max_element(pClass, pClass+m_nClasses);
                    int label = std::distance(pClass, pMax);
                    double score = layer.qint8ToFp32(pClass[label]);
                    score = sigmoid(score) * sigmoid(conf);
                    if (score > m_pThresholds[label]) {
                        uint8_t* pBox = &pSrcData[index];
                        float cx = sigmoid(layer.qint8ToFp32(pBox[0]));
                        cx = (cx * 2.f - 0.5f + x) * stride;
                        float cy = sigmoid(layer.qint8ToFp32(pBox[1]));
                        cy = (cy * 2.f - 0.5f + y) * stride;
                        float bw = sigmoid(layer.qint8ToFp32(pBox[2]));
                        bw = powf(bw * 2.f, 2) * m_vVecAnchors[outIndex][a*2];
                        float bh = sigmoid(layer.qint8ToFp32(pBox[3]));
                        bh = powf(bh * 2.f, 2) * m_vVecAnchors[outIndex][a*2+1];

                        tmpBox.cx = cx;
                        tmpBox.cy = cy;
                        tmpBox.bw = bw;
                        tmpBox.bh = bh;
                        tmpBox.label = label;
                        tmpBox.prob = score;

                        m_BoxesPerGroup[m_pGroup[label]].emplace_back(tmpBox);
                    }
                }
                index += step;
            }
        }
    }
}

void DetectionN::Detection::getFilteredCandidateBoxes(MyLayer& layer, int outIndex) {
    const int stride = m_vecStrides[outIndex];
    const int num_grid_x = (m_nInWidth + stride - 1) / stride;
    const int num_grid_y = (m_nInHeight + stride - 1) / stride;

    int buf_x, buf_y, buf_i;
    int step = 5 + m_nClasses;
    int index = 0;
    BBox tmpBox;
    memset(&tmpBox, 0, sizeof(BBox));
    uint8_t* pSrcData = layer.getQDataPointer();
    int nAnchors = m_vVecAnchors[outIndex].size()/2;
    for (int y=0; y<num_grid_y; y++) {
        for (int x=0; x<num_grid_x; x++) {
            for (int a=0; a<nAnchors; a++) {
                double conf = layer.qint8ToFp32(pSrcData[index+4]);
                if (conf > INV_SIGMOID_01) {
                    uint8_t* pClass = &pSrcData[index+5];
                    auto pMax = std::max_element(pClass, pClass+m_nClasses);
                    int label = std::distance(pClass, pMax);
                    double score = layer.qint8ToFp32(pClass[label]);
                    score = sigmoid(score) * sigmoid(conf);
                    if (score > m_pThresholds[label]) {
                        uint8_t* pBox = &pSrcData[index];
                        float cx = sigmoid(layer.qint8ToFp32(pBox[0]));
                        cx = (cx * 2.f - 0.5f + x) * stride;
                        float cy = sigmoid(layer.qint8ToFp32(pBox[1]));
                        cy = (cy * 2.f - 0.5f + y) * stride;
                        float bw = sigmoid(layer.qint8ToFp32(pBox[2]));
                        bw = powf(bw * 2.f, 2) * m_vVecAnchors[outIndex][a*2];
                        float bh = sigmoid(layer.qint8ToFp32(pBox[3]));
                        bh = powf(bh * 2.f, 2) * m_vVecAnchors[outIndex][a*2+1];

                        buf_x = ((int)cx) >> 2;
                        buf_y = ((int)cy) >> 2;
                        buf_i = (buf_x << 12) + (buf_y << 4) + label;
                        if (score > m_pConfBuffer[buf_i]) {
                            m_pConfBuffer[buf_i] = score;
                            m_vecIndexSaver.push_back(buf_i);

                            tmpBox.cx = cx;
                            tmpBox.cy = cy;
                            tmpBox.bw = bw;
                            tmpBox.bh = bh;
                            tmpBox.label = label;
                            tmpBox.prob = score;

                            m_BoxesPerGroup[m_pGroup[label]].emplace_back(tmpBox);
                        }
                    }
                }
                index += step;
            }
        }
    }
}

void DetectionN::Detection::NMS(std::vector<BBox>& rst, std::vector<BBox>& candBoxes) {
    if (candBoxes.size() == 0) {
        return;
    }
    int size = candBoxes.size();
    std::stable_sort(candBoxes.begin(), candBoxes.end(), [=](const BBox& l, const BBox& r){return l.prob > r.prob;});

    bool* pValidIndexes = new bool[size];
    memset(pValidIndexes, 1, size);
    float* pData = new float[5*size];
    for (int i = 0; i < size; i++) {
        pData[i*5+0] = candBoxes[i].cx - candBoxes[i].bw/2; // x1
        pData[i*5+1] = candBoxes[i].cy - candBoxes[i].bh/2; // y1
        pData[i*5+2] = candBoxes[i].cx + candBoxes[i].bw/2; // x2
        pData[i*5+3] = candBoxes[i].cy + candBoxes[i].bh/2; // y2
        pData[i*5+4] = candBoxes[i].bh * candBoxes[i].bw;
    }

    for (int m = 0; m < size; m++) {
        if (!pValidIndexes[m]) continue;
        rst.push_back(candBoxes[m]);
        for (int n = m + 1; n < size; n++) {
            if (!pValidIndexes[n]) continue;
            float *lbox = pData + 5*m;
            float *rbox = pData + 5*n;
            float interBox[] = {
                std::max(lbox[0] , rbox[0]),
                std::max(lbox[1] , rbox[1]),
                std::min(lbox[2] , rbox[2]),
                std::min(lbox[3] , rbox[3]),
            };
            if (interBox[1] >= interBox[3] || interBox[0] >= interBox[2])
                continue;
            float interArea = (interBox[3] - interBox[1] + 1) * (interBox[2] - interBox[0] + 1);
            if (interArea > (lbox[4] + rbox[4] - interArea) * m_IOUThresh) {
                pValidIndexes[n] = false;
            }
        }
    }

    delete[] pData;
    delete[] pValidIndexes;
}

void DetectionN::Detection::setParam(SET_PARAM type, float const * const value, int size) {
    if (size < 0) return;

    if (type == SET_PARAM::DET_SCORETHRESH) {
        if (size >= m_nClasses) memcpy(m_pThresholds, value, m_nClasses*sizeof(float));
        else memcpy(m_pThresholds, value, size*sizeof(float));
        printf("Set score thresholds successfully\n");
    }
    else if (type == SET_PARAM::DET_SHRINKBOX) {
        if (size >= m_nClasses) memcpy(m_pThresholds, value, m_nClasses*sizeof(float));
        else memcpy(m_pThresholds, value, size*sizeof(float));
        printf("Set shrink ratio successfully\n");
    }
    else if (type == SET_PARAM::DET_IOUTHRESH) {
        m_IOUThresh = *value;
        printf("Set iou threshold successfully\n");
    }
    else if (type == SET_PARAM::DET_GROUP) {
        if (size >= m_nClasses) memcpy(m_pGroup, value, m_nClasses*sizeof(int));
        else memcpy(m_pGroup, value, size*sizeof(int));
        printf("Set group successfully\n");
    }
    else if (type == SET_PARAM::IMG_CROSSROWS) {
        m_nCrossRows = static_cast<int>(*value);
        printf("Set cross rows successfullt\n");
    }
    else if (type == SET_PARAM::IMG_NEWROWS) {
        m_nNewRows = static_cast<int>(*value);
        printf("Set new rows successfullt\n");
    }
}

const void* DetectionN::Detection::getParam(GET_PARAM type) {
    if (type == GET_PARAM::DET_NCLASS) {
        return &m_nClasses;
    } 
    else if (type == GET_PARAM::IMG_NEWROWS) {
        return &m_nNewRows;
    }
    else if (type == GET_PARAM::IMG_CROSSROWS) {
        return &m_nCrossRows;
    }
    else {
        printf("Get value by %d not supported yet\n", static_cast<int>(type));
        return nullptr;
    }
}
