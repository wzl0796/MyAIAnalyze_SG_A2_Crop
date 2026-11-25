#include "InstanceSeg.h"

using namespace InstanceSegN;

InstanceSeg::InstanceSeg(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig): AI_BASE(model_path, mapConfig) {
    printf("Init InstanceSeg Model ...\n");
    if (m_Snpe == nullptr) return;

    if (m_mapConfig[CONFIG_K_INSSEG_NFGMASK].size() == 0) {
        m_nFgMaskCh = DEFAULT_NFGMASKCH;
        printf("m_nFgMaskCh1: %d\n", m_nFgMaskCh);
    }
    else {
        m_nFgMaskCh = atoi(m_mapConfig[CONFIG_K_INSSEG_NFGMASK][0].c_str());
        printf("m_nFgMaskCh2: %d\n", m_nFgMaskCh);
    }
    
    int nOutNodes = m_outTensors.size();
    int nAnchors = m_mapConfig[CONFIG_K_DET_ANCHORS].size() / nOutNodes / 2;
    int outFeatSize0 = m_ApplicationOutputBuffers.at(m_outTensors.at(0)).size();
    int outFeatSizeIns = m_ApplicationOutputBuffers.at(m_outTensors.at(nOutNodes-1)).size();
    if (nAnchors == 0) { // 设置默认值
        m_vecStrides.push_back(8);
        m_vecStrides.push_back(16);
        m_vecStrides.push_back(32);
        m_vVecAnchors.emplace_back(std::vector<int>{10, 13, 16, 30, 33, 23});
        m_vVecAnchors.emplace_back(std::vector<int>{30, 61, 62, 45, 59, 119});
        m_vVecAnchors.emplace_back(std::vector<int>{116, 90, 156, 198, 373, 326});
        m_nClasses =  outFeatSize0 / (m_nInHeight / 8) / (m_nInWidth / 8) / 3 - 5 - m_nFgMaskCh;
        m_sampleRate = (int)sqrt((m_nInHeight * m_nInWidth * m_nFgMaskCh) / outFeatSizeIns);
        printf(" m_nInHeight=%d, m_nInWidth=%d, m_nFgMaskCh=%d, m_sampleRate=%d\n",m_nInHeight, m_nInWidth, m_nFgMaskCh, m_sampleRate);
        if (m_nClasses <= 0 || m_nClasses > MAX_CLASSES_NUM) {
            printf("Failed to compute nClass (%d)!\n", m_nClasses);
            releaseSNPE();
            return;
        }
        printf("nClasses: %d\n", m_nClasses);
    }
    else { // 解析Anchor，计算nClass
        float fNClasses = 0.0;
        int stride = m_nInHeight < 100? 2 : 4; // 履带机stride从8开始， 通道机从4开始
        while (fNClasses <=0 || fNClasses > MAX_CLASSES_NUM || fNClasses != (int)fNClasses) {
            stride <<= 1;
            fNClasses = outFeatSize0 / (m_nInHeight / stride) / (m_nInWidth / stride) / nAnchors - 5 - m_nFgMaskCh;
            m_sampleRate = (int)sqrt((m_nInHeight * m_nInWidth * m_nFgMaskCh) / outFeatSizeIns);
            printf(" m_nInHeight=%d, m_nInWidth=%d, , m_nFgMaskCh=%d, m_sampleRate=%d\n",m_nInHeight, m_nInWidth, m_nFgMaskCh, m_sampleRate);

            if (stride > 32) {
                printf("Failed to compute nClass (%d)!\n", (int)fNClasses);
                releaseSNPE();
                return;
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

    m_fMaskThresh = 0.3;
    m_IOUThresh = 0.4;
    m_pThresholds = (float*)malloc(m_nClasses*sizeof(float));
    m_pGroup = (int*)malloc(m_nClasses*sizeof(float));
    m_BoxesPerGroup.resize(m_nClasses);
    for (int i=0; i<m_nClasses; i++) {
        m_pThresholds[i] = 0.1;
        m_pGroup[i] = i;
    }

    printf("InstanceSeg model initializing successfully!\n");
    fflush(0);
}

InstanceSeg::~InstanceSeg() {
    if (m_pThresholds != nullptr) {
        free(m_pThresholds);
        m_pThresholds = nullptr;
    }
    if (m_pGroup != nullptr) {
        free(m_pGroup);
        m_pGroup = nullptr;
    }
    printf("Detction resources released\n");
    fflush(0);
}

OUT_TYPE InstanceSeg::getOutputType() {
    return OUT_TYPE::VECBOXMAT;
}

void InstanceSeg::doPostProcessVecBoxMat(std::vector<BBox> &vecBox, std::vector<cv::Mat> &vecMat) {

    vecMat.clear();
    vecBox.clear();
    for (int c=0; c<m_nClasses; c++) {
        m_BoxesPerGroup[c].clear();
    }

    for (int i=0; i<m_outTensors.size()-1; i++) {
        const char* name = m_outTensors.at(i);
        MyLayer layer(name, m_OutputMap, m_ApplicationOutputBuffers);
        getCandidateBoxes(layer, i);
    }

    for (int c=0; c<m_nClasses; c++) {
        NMS(vecBox, m_BoxesPerGroup[c]);
    }

    const char* matName = m_outTensors.at(m_outTensors.size()-1);
    MyLayer matLayer(matName, m_OutputMap, m_ApplicationOutputBuffers);
    getFgMask(matLayer, vecBox, vecMat);
}

void InstanceSeg::getCandidateBoxes(MyLayer& layer, int outIndex) {
    const int stride = m_vecStrides[outIndex];
    const int num_grid_x = (m_nInWidth + stride - 1) / stride;
    const int num_grid_y = (m_nInHeight + stride - 1) / stride;

    int step = 5 + m_nClasses + m_nFgMaskCh;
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

                        for (int t=0; t<m_nFgMaskCh; t++) {
                            tmpBox.ex_info[t] = layer.qint8ToFp32(pBox[5+m_nClasses+t]);
                        }

                        m_BoxesPerGroup[m_pGroup[label]].emplace_back(tmpBox);
                    }
                }
                index += step;
            }
        }
    }
}

void InstanceSeg::NMS(std::vector<BBox>& rst, std::vector<BBox>& candBoxes) {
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

void InstanceSeg::getFgMask(MyLayer& layer, std::vector<BBox> &vecBox, std::vector<cv::Mat> &vecMat) {

    for (int n=vecBox.size()-1; n>=0; n--) {
        BBox& box = vecBox[n];
        //  ----- base m_sampleRate, (left,top)-1 , (right, bottom)+1 ----- //
        int x1 = box.cx - box.bw/2;
        int x2 = box.cx + box.bw/2;
        int y1 = box.cy - box.bh/2;
        int y2 = box.cy + box.bh/2;

        //  ----- base m_sampleRate to compute box ----- //
        x1 = x1 <= 0? 0: x1/m_sampleRate;
        y1 = y1 <= 0? 0: y1/m_sampleRate;
        x2 = x2 >= m_nInWidth? (m_nInWidth-1)/m_sampleRate: x2/m_sampleRate;
        y2 = y2 >= m_nInHeight? (m_nInHeight-1)/m_sampleRate: y2/m_sampleRate;

        if((x2-x1)<=0 || (y2-y1)<=0 || x2>=m_nInWidth || y2>=m_nInHeight){
            vecBox.erase(vecBox.begin() + n);
            continue;
        }

        //  ----- update box ----- //
        box.cx = (x1+x2)*m_sampleRate/2;
        box.cy = (y1+y2)*m_sampleRate/2;
        box.bw = (x2-x1)*m_sampleRate;
        box.bh = (y2-y1)*m_sampleRate;

        //  ----- update mat ----- //
        cv::Mat rstMat = cv::Mat(y2-y1, x2-x1, CV_8UC1);
        uint8_t* pdata = rstMat.data;
        int idx_mat = 0;
        for (int y=y1; y<y2; y++) {
            int idx_layer = (y * m_nInWidth/m_sampleRate + x1) * m_nFgMaskCh;
            for (int x=x1; x<x2; x++) {
                float score = 0;
                for (int k=0; k<m_nFgMaskCh; k++) {
                    score += layer.readFp32Data(idx_layer+k)*box.ex_info[k];
                }
                pdata[idx_mat] = score > m_fMaskThresh? 1: 0;
                idx_mat++;
                idx_layer += m_nFgMaskCh;
            }
        }

        vecMat.push_back(rstMat);
    }
    std::reverse(vecMat.begin(), vecMat.end());
}

void InstanceSeg::setParam(SET_PARAM type, float const * const value, int size) {
    if (size < 0) return;

    if (type == SET_PARAM::DET_SCORETHRESH) {
        if (size >= m_nClasses) memcpy(m_pThresholds, value, m_nClasses*sizeof(float));
        else memcpy(m_pThresholds, value, size*sizeof(float));
        printf("Set score thresholds successfully\n");
    }
    else if (type == SET_PARAM::DET_IOUTHRESH) {
        m_IOUThresh = *value;
        printf("Set iou threshold successfully\n");
    }
    else if (type == SET_PARAM::INSSEG_MASKTRHESH) {
        m_fMaskThresh = *value;
        printf("Set fg mask threshold successfully\n");
    }
    else if (type == SET_PARAM::SHAPE_SELECT_FLAG) {
        m_shapeFlag = static_cast<bool>(*value);
        printf("Set shape select flag\n");
    }
    else {
        AI_BASE::setParam(type, value, size);
    }

}

const void* InstanceSeg::getParam(GET_PARAM type) {

    if (type == GET_PARAM::REG_SCALE_RATE) {
        return &m_sampleRate;
    }
    else if (type == GET_PARAM::DET_NCLASS) {
        return &m_nClasses;
    }
    else if (type == GET_PARAM::IMG_COLS) {
        return &m_nInWidth;
    }
    else if (type == GET_PARAM::SHAPE_SELECT_FLAG) {
        return &m_shapeFlag;
    }
    return AI_BASE::getParam(type);
}
