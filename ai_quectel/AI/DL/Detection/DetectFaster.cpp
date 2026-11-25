#include "DetectFaster.h"

using namespace DetectionN;

int debug = 0;

DetectionN::DetectFaster::DetectFaster(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig): Detection(model_path, mapConfig) {
    printf("Init DetectFaster Model ...\n");
    if (m_Snpe == nullptr) return;

    // m_nClasses = m_nClasses - 2;
    // printf("Update nClasss to %d\n", m_nClasses);

    printf("DetectFaster model initializing successfully!\n");
    fflush(0);
}

DetectionN::DetectFaster::~DetectFaster() {
    printf("Detect+Quan resources released!\n");
    fflush(0);
}

void DetectionN::DetectFaster::doPostProcessBox(std::vector<BBox> &vecBoxes) { //主要负责后处理逻辑，不涉及具体细节
    
    vecBoxes.clear();
    for (int c=0; c<m_nClasses; c++) {
        m_BoxesPerGroup[c].clear();
    }
    auto tGetBoxPre = std::chrono::high_resolution_clock::now();
    for(int i=0; i < m_outTensors.size(); i++) {
        const char* name = m_outTensors.at(i);
        MyLayer layer(name, m_OutputMap, m_ApplicationOutputBuffers);
        getCandidateBoxes(layer, i);
    }
    auto tGetBoxAfter = std::chrono::high_resolution_clock::now();
    double tGetBoxCost = std::chrono::duration<float,std::milli>(tGetBoxAfter - tGetBoxPre).count();
    int box_count = 0;
    for (auto boxes: m_BoxesPerGroup) {
        box_count += boxes.size();
    }
    printf("Box number before NMS: %d\n", box_count);
    auto tNmsPre = std::chrono::high_resolution_clock::now();
    for (int c=0; c<m_nClasses; c++) {
        if (debug == 0) {
            NMS(vecBoxes, m_BoxesPerGroup[c]);
        }
        else if (debug == 2) {
            for(BBox& box: m_BoxesPerGroup[c]) vecBoxes.push_back(box);
        }
    }
    auto tNmsAfter = std::chrono::high_resolution_clock::now();
    double tNmsCost = std::chrono::duration<float,std::milli>(tNmsAfter - tNmsPre).count();
    printf("getBox: %f ms  Nms: %f ms\n", tGetBoxCost, tNmsCost);
    printf("Box number after NMS: %d\n", vecBoxes.size());
}

void DetectionN::DetectFaster::getCandidateBoxes(MyLayer& layer, int outIndex) {
    const float stride = STRIDES[outIndex];
    const int num_grid_x = (m_nInWidth + stride - 1) / stride;
    const int num_grid_y = (m_nInHeight + stride - 1) / stride;

    int step = 5 + m_nClasses + m_nQuanNum;
    int index = 0;
    BBox tmpBox;
    memset(&tmpBox, 0, sizeof(BBox));
    uint8_t* pSrcData = layer.getQDataPointer();
    for (int y=0; y<num_grid_y; y++) {
        for (int x=0; x<num_grid_x; x++) {
            for (int a=0; a<3; a++) {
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
                        bw = powf(bw * 2.f, 2) * ANCHORS[outIndex][a*2];
                        float bh = sigmoid(layer.qint8ToFp32(pBox[3]));
                        bh = powf(bh * 2.f, 2) * ANCHORS[outIndex][a*2+1];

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

void DetectionN::DetectFaster::NMS(std::vector<BBox>& rst, std::vector<BBox>& candBoxes) {
    if (candBoxes.size() == 0) {
        return;
    }
    auto tSortPre = std::chrono::high_resolution_clock::now();
    int size = candBoxes.size();
    std::stable_sort(candBoxes.begin(), candBoxes.end(), [=](const BBox& l, const BBox& r){return l.prob > r.prob;});
    auto tSortAfter = std::chrono::high_resolution_clock::now();
    double tSortCost = std::chrono::duration<float,std::milli>(tSortAfter - tSortPre).count();

    bool* pValidIndexes = new bool[size];
    memset(pValidIndexes, 1, size);

    auto tFilterPre = std::chrono::high_resolution_clock::now();
    for (int m = 0; m < size; m++) {
        if (!pValidIndexes[m]) continue;
        rst.push_back(candBoxes[m]);
        for (int n = m + 1; n < size; n++) {
            if (!pValidIndexes[n]) continue;

            int dist = abs(candBoxes[m].cx - candBoxes[n].cx) + abs(candBoxes[m].cy - candBoxes[n].cy);
            if (dist >= 10) continue;
            if (dist < 10) pValidIndexes[n] = false;
        }
    }
    auto tFilterAfter = std::chrono::high_resolution_clock::now();
    double tFilterCost = std::chrono::duration<float,std::milli>(tFilterAfter - tFilterPre).count();
    printf("sort: %f ms  filter: %f ms\n", tSortCost, tFilterCost);

    delete[] pValidIndexes;
}

void DetectionN::DetectFaster::setParam(SET_PARAM type, float const * const value, int size) {
    if (size < 0) return;

    if (type == SET_PARAM::DEBUG) {
        debug = static_cast<int>(*value);
    }
    else {
        printf("Set value by %d not supported yet\n", static_cast<int>(type));
    }
}
