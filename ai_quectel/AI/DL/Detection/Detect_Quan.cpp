#include "Detect_Quan.h"

using namespace DetectionN;

DetectionN::Detect_Quan::Detect_Quan(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig): Detection(model_path, mapConfig) {
    printf("Init Detect_Quan Model ...\n");
    if (m_Snpe == nullptr) return;

    if (m_mapConfig[CONFIG_K_QUAN_NUM].size() > 0) {
        m_nQuanNum = atoi(m_mapConfig[CONFIG_K_QUAN_NUM][0].c_str());
        if (m_nQuanNum > MAX_EXTRA_INFO_NUM || m_nQuanNum < 0) {
            printf("Quan Number out of range, supported value: [0, %d], input value: %d\n", MAX_EXTRA_INFO_NUM, m_nQuanNum);
            releaseSNPE();
            return;
        }
        m_nClasses = m_nClasses - m_nQuanNum;

        printf("update nClass: %d nQuan: %d\n", m_nClasses, m_nQuanNum);

    }
    else {
        printf("%s not found in config file, Detect_Quan model init failed, release SNPE resources.\n", CONFIG_K_QUAN_NUM);
        releaseSNPE();
        return;
    }

    printf("Detect+Quan model initializing successfully!\n");
    fflush(0);
}

DetectionN::Detect_Quan::~Detect_Quan() {
    printf("Detect+Quan resources released!\n");
    fflush(0);
}

void DetectionN::Detect_Quan::getCandidateBoxes(MyLayer& layer, int outIndex) {
    const float stride = m_vecStrides[outIndex];
    const int num_grid_x = (m_nInWidth + stride - 1) / stride;
    const int num_grid_y = (m_nInHeight + stride - 1) / stride;

    int step = 5 + m_nClasses + m_nQuanNum;
    int index = 0;
    BBox tmpBox;
    memset(&tmpBox, 0, sizeof(BBox));
    uint8_t* pSrcData = layer.getQDataPointer();
    for (int y=0; y<num_grid_y; y++) {
        for (int x=0; x<num_grid_x; x++) {
            for (int a=0; a<m_outTensors.size(); a++) {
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

                        uint8_t* pQuan = &pSrcData[index + 5 + m_nClasses];
                        for (int q=0; q<m_nQuanNum; q++) {
                            tmpBox.ex_info[q] = sigmoid(layer.qint8ToFp32(pQuan[q]));
                        }

                        m_BoxesPerGroup[m_pGroup[label]].emplace_back(tmpBox);
                    }
                }
                index += step;
            }
        }
    }
}
