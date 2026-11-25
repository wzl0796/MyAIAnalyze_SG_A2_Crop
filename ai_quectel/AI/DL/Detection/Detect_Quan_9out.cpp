#include "Detect_Quan_9out.h"

using namespace DetectionN;

DetectionN::Detect_Quan_9out::Detect_Quan_9out(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig): Detection(model_path, mapConfig) {
    printf("Init Detect_Quan_9out Model ...\n");
    if (m_Snpe == nullptr) return;
    
    if (m_mapConfig[CONFIG_K_QUAN_NUM].size() > 0) {
        m_nQuanNum = atoi(m_mapConfig[CONFIG_K_QUAN_NUM][0].c_str());
        if (m_nQuanNum > MAX_EXTRA_INFO_NUM || m_nQuanNum < 0) {
            printf("Quan Number out of range, supported value: [0, %d], input value: %d\n", MAX_EXTRA_INFO_NUM, m_nQuanNum);
            releaseSNPE();
            return;
        }
        m_nClasses = m_ApplicationOutputBuffers.at(m_outTensors.at(1)).size() / (m_nInHeight / 8) / (m_nInWidth / 8) / 3;
        printf("update nClass: %d nQuan: %d\n", m_nClasses, m_nQuanNum);
        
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
        m_pThresholds = (float*)malloc(m_nClasses*sizeof(float));
        m_pBoxShrinkRatio = (float*)malloc(m_nClasses*sizeof(float));
        m_pGroup = (int*)malloc(m_nClasses*sizeof(float));
        m_BoxesPerGroup.resize(m_nClasses);
        for (int i=0; i<m_nClasses; i++) {
            m_pThresholds[i] = 0.1;
            m_pBoxShrinkRatio[i] = 1.0;
            m_pGroup[i] = i;
        }

    }
    else {
        printf("%s not found in config file, Detect_Quan model init failed, release SNPE resources.\n", CONFIG_K_QUAN_NUM);
        releaseSNPE();
        return;
    }

    printf("Detect+Quan_9out model initializing successfully!\n");
    fflush(0);
}

DetectionN::Detect_Quan_9out::~Detect_Quan_9out() {
    printf("Detect+Quan_9out resources released!\n");
    fflush(0);
}

void DetectionN::Detect_Quan_9out::doPostProcessBox(std::vector<BBox> &vecBoxes) {
    for (int c=0; c<m_nClasses; c++) {
        m_BoxesPerGroup[c].clear();
    }
    for(int i=0; i < m_outTensors.size()/3; i++) {
        MyLayer layer_box(m_outTensors.at(i*3), m_OutputMap, m_ApplicationOutputBuffers);
        MyLayer layer_cls(m_outTensors.at(i*3+1), m_OutputMap, m_ApplicationOutputBuffers);
        MyLayer layer_qua(m_outTensors.at(i*3+2), m_OutputMap, m_ApplicationOutputBuffers);
        getCandidateBoxes(layer_box, layer_cls, layer_qua, i);
    }
    for (int c=0; c<m_nClasses; c++) {
        NMS(vecBoxes, m_BoxesPerGroup[c]);
    }
}

void DetectionN::Detect_Quan_9out::getCandidateBoxes(MyLayer& layer_box, MyLayer& layer_cls, MyLayer& layer_qua, int outIndex) {
    const float stride = m_vecStrides[outIndex];
    const int num_grid_x = (m_nInWidth + stride - 1) / stride;
    const int num_grid_y = (m_nInHeight + stride - 1) / stride;

    int step_box = 5;
    int step_cls = m_nClasses;
    int step_qua = m_nQuanNum;
    int i_box = 0;
    int i_cls = 0;
    int i_qua = 0;
    BBox tmpBox;
    memset(&tmpBox, 0, sizeof(BBox));
    uint8_t* pSrcBox = layer_box.getQDataPointer();
    uint8_t* pSrcCls = layer_cls.getQDataPointer();
    uint8_t* pSrcQua = layer_qua.getQDataPointer();
    for (int y=0; y<num_grid_y; y++) {
        for (int x=0; x<num_grid_x; x++) {
            for (int a=0; a<m_outTensors.size(); a++) {
                double conf = layer_box.qint8ToFp32(pSrcBox[i_box+4]);
                if (conf > INV_SIGMOID_01) {
                    uint8_t* pClass = &pSrcCls[i_cls];
                    auto pMax = std::max_element(pClass, pClass+m_nClasses);
                    int label = std::distance(pClass, pMax);
                    double score = layer_cls.qint8ToFp32(pClass[label]);
                    score = sigmoid(score) * sigmoid(conf);
                    if (score > m_pThresholds[label]) {
                        uint8_t* pBox = &pSrcBox[i_box];
                        float cx = sigmoid(layer_box.qint8ToFp32(pBox[0]));
                        cx = (cx * 2.f - 0.5f + x) * stride;
                        float cy = sigmoid(layer_box.qint8ToFp32(pBox[1]));
                        cy = (cy * 2.f - 0.5f + y) * stride;
                        float bw = sigmoid(layer_box.qint8ToFp32(pBox[2]));
                        bw = powf(bw * 2.f, 2) * m_vVecAnchors[outIndex][a*2];
                        float bh = sigmoid(layer_box.qint8ToFp32(pBox[3]));
                        bh = powf(bh * 2.f, 2) * m_vVecAnchors[outIndex][a*2+1];

                        tmpBox.cx = cx;
                        tmpBox.cy = cy;
                        tmpBox.bw = bw;
                        tmpBox.bh = bh;
                        tmpBox.label = label;
                        tmpBox.prob = score;

                        uint8_t* pQuan = &pSrcQua[i_qua];
                        for (int q=0; q<m_nQuanNum; q++) {
                            tmpBox.ex_info[q] = sigmoid(layer_qua.qint8ToFp32(pQuan[q]));
                        }

                        m_BoxesPerGroup[m_pGroup[label]].emplace_back(tmpBox);
                    }
                }
                i_box += step_box;
                i_cls += step_cls;
                i_qua += step_qua;
            }
        }
    }
}
