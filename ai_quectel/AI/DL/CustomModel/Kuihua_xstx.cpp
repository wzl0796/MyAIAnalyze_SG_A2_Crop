#include "Kuihua_xstx.h"

using namespace DetectionN;

// 色选模型处理(384+64)*2048
// 形选模型处理(192+64)*1024，256=64拼图+128剔除行+64保留，保证剔除区域瓜子能看完整
// 单像素实际对应0.169mm
// 不对杂质和仁进行形选
static std::vector<std::string> g_xs_ignore_names; // 过滤的类别名称
static std::vector<int> g_xs_ignore_index; // 原始过滤类别
static std::vector<int> g_xs_ignore_cls; // 真实过滤类别

static int g_nClassses;

static int g_nDetBufSize;
static int g_nQuanBufSize;
static int g_nOriInputSize;
static cv::Mat g_matOriInput;
static cv::Mat g_matResizeInput;
static int g_nDetBufBais;
static int g_nQuanBufBais;

DL_CUSTOM_N::Kuihua_XSTX::Kuihua_XSTX(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig): Detection(model_path, mapConfig) {
    printf("Init Kuihua_XSTX model ...\n");

    std::unordered_map<std::string, std::vector<std::string>> quaMapConfig;
    quaMapConfig[CONFIG_K_PLATFORM] = std::vector<std::string>{CONFIG_DEFAULT_PLATFORM};
    quaMapConfig[CONFIG_K_INODES] = std::vector<std::string>{CONFIG_DEFAULT_INODES};
    quaMapConfig[CONFIG_K_MODELTYPE] = std::vector<std::string>{AIMODEL_DET_QUAN_9OUT};
    // quaMapConfig[CONFIG_K_OUTNODES] = std::vector<std::string>{"308", "311", "314", "386", "389", "392", "464", "467", "470"};
    quaMapConfig[CONFIG_K_OUTNODES] = std::vector<std::string>{"308", "311", "314", "424", "427", "430"};
    quaMapConfig[CONFIG_K_QUAN_NUM] = std::vector<std::string>{"2"};

    std::string qmodel_path = std::string(model_path) + "2";
    m_qModel = new Detect_Quan_9out(qmodel_path.c_str(), quaMapConfig);
    if (! m_qModel->isAvailable()) {
        printf("Quan model init failed\n");
        releaseSNPE();
        return;
    }
    const int qmodel_nc = *static_cast<const int*>(m_qModel->getParam(GET_PARAM::DET_NCLASS));
    if (qmodel_nc != 1) {
        printf("Qmodel: nClasses != 1\n");
        releaseSNPE();
        return;
    }

    if (m_nInHeight != 448) {
        printf("Failed to build detect model with height %d\n", m_nInHeight);
        releaseSNPE();
        return;
    }
    if (m_qModel->getModelInputHeight() != 256) {
        printf("Failed to build detect_quan model with height %d\n", m_nInHeight);
        releaseSNPE();
        return;
    }

    m_nScale = 2;
    g_nClassses = m_nClasses + 1;

    g_nDetBufSize = 64 * 2048 * 3;
    g_nQuanBufSize = 64 * 1024 * 3;
    g_nOriInputSize = 384 * 2048 * 3;

    g_matOriInput = cv::Mat(384, 2048, CV_8UC3, m_pInputData + g_nDetBufSize);
    g_matResizeInput = cv::Mat(192, 1024, CV_8UC3, m_qModel->getInputPointer() + g_nQuanBufSize);

    g_nDetBufBais = 192*2048*3;
    g_nQuanBufBais = 64*1024*3;
    
    g_xs_ignore_names = mapConfig[CONFIG_K_KHXSTX_IGNORE_NAMES];
    for (int i=0; i<m_labels.size(); i++) {
        for (std::string ignore_name: g_xs_ignore_names) {
            if (ignore_name.compare(m_labels[i]) == 0) {
                g_xs_ignore_index.emplace_back(i);
                break;
            }
        }
    }

    printf("Kuihua_XSTX model initializing successfully\n");
    fflush(0);
}

DL_CUSTOM_N::Kuihua_XSTX::~Kuihua_XSTX(){
    delete m_qModel;
    printf("Kuihua_XSTX resources released\n");
}

uint8_t* DL_CUSTOM_N::Kuihua_XSTX::getInputPointer() {
    return m_pInputData + g_nDetBufSize;
}

int DL_CUSTOM_N::Kuihua_XSTX::getModelInputHeight() {
    return 384;
}

bool DL_CUSTOM_N::Kuihua_XSTX::doInference() {
    cv::resize(g_matOriInput, g_matResizeInput, cv::Size2d(g_matResizeInput.cols, g_matResizeInput.rows), cv::INTER_AREA);

    Detection::doInference();
    m_qModel->doInference();

    memcpy(m_qModel->getInputPointer(), g_matResizeInput.data+g_nQuanBufBais, g_nQuanBufSize);
    memcpy(m_pInputData, g_matOriInput.data+g_nDetBufBais, g_nDetBufSize);

    return true;
}

void DL_CUSTOM_N::Kuihua_XSTX::doPostProcessBox(std::vector<BBox> &vecBoxes) {
    std::vector<BBox> vecQuaBoxes;

    Detection::doPostProcessBox(vecBoxes);
    m_qModel->doPostProcessBox(vecQuaBoxes);

    for (int i=vecBoxes.size()-1; i>=0; i--) {
        BBox& box = vecBoxes[i];
        int y1 = box.cy - box.bh/2;
        int y2 = box.cy + box.bh/2;
        if (y2 < 64) {
            vecBoxes.erase(vecBoxes.begin()+i);
            continue;
        }
        if (y1 > 64) {
            box.cy -= 64;
        }
        else {
            box.bh = y2 - 64;
            box.cy = box.bh / 2;
        }
    }

    for (int i=vecQuaBoxes.size()-1; i>=0; i--) {
        BBox& qBox = vecQuaBoxes[i];
        if (qBox.prob < 0.9) continue;
        
        qBox.bh *= m_nScale;
        qBox.bw *= m_nScale;
        qBox.cx *= m_nScale;
        qBox.cy *= m_nScale;

        int y1 = qBox.cy - qBox.bh/2;
        int y2 = qBox.cy + qBox.bh/2;

        // printf("cx:%d cy:%d bh:%d bw:%d\n", qBox.cx, qBox.cy, qBox.bh, qBox.bw);
        if (y2 < 128) {
            vecQuaBoxes.erase(vecQuaBoxes.begin()+i);
            continue;
        }

        if (y1 < 10 || y2 > 502) {
            vecQuaBoxes.erase(vecQuaBoxes.begin()+i);
            continue;
        }

        float dig_len = sqrt(pow(qBox.bh, 2) + pow(qBox.bw, 2));
        qBox.ex_info[0] = qBox.ex_info[0] * dig_len;
        qBox.ex_info[1] = qBox.ex_info[1] * dig_len;

        if (qBox.ex_info[0] < 50) {
            vecQuaBoxes.erase(vecQuaBoxes.begin()+i);
            continue;
        }
        float lsrate = qBox.ex_info[0] / qBox.ex_info[1];
        if (lsrate < 1.5 && qBox.ex_info[0] < 100) {
            vecQuaBoxes.erase(vecQuaBoxes.begin()+i);
            continue;
        }

        if (y1 > 128) {
            qBox.cy -= 128;
        }
        else {
            qBox.cy = (y2 - 128)/2;
            qBox.bh = y2 - 128;
        }
    }

    for (BBox& box: vecBoxes) {
        box.label++;
    }

    int len_detBox = vecBoxes.size();
    int len_quaBox = vecQuaBoxes.size();
    
    // printf("len_dbox:%d len_qbox:%d\n", len_detBox, len_quaBox);

    int* pDetBoxData = new int[4*len_detBox];
    for (int i=0; i<len_detBox; i++) {
        int idx = i << 2;
        pDetBoxData[idx+0] = vecBoxes[i].cx - vecBoxes[i].bw/2; 
        pDetBoxData[idx+1] = vecBoxes[i].cy - vecBoxes[i].bh/2; 
        pDetBoxData[idx+2] = vecBoxes[i].cx + vecBoxes[i].bw/2; 
        pDetBoxData[idx+3] = vecBoxes[i].cy + vecBoxes[i].bh/2; 
    }
    int* pQuaBoxData = new int[4*len_quaBox];
    for (int i=0; i<len_quaBox; i++) {
        int idx = i << 2;
        pQuaBoxData[idx+0] = vecQuaBoxes[i].cx - vecQuaBoxes[i].bw/2; 
        pQuaBoxData[idx+1] = vecQuaBoxes[i].cy - vecQuaBoxes[i].bh/2; 
        pQuaBoxData[idx+2] = vecQuaBoxes[i].cx + vecQuaBoxes[i].bw/2; 
        pQuaBoxData[idx+3] = vecQuaBoxes[i].cy + vecQuaBoxes[i].bh/2; 
    }

    bool* pValid = new bool[len_quaBox];
    memset(pValid, 1, len_quaBox);

    for (int i=0; i<len_detBox; i++) {
        int nMatch = -1;
        for (int j=0; j<len_quaBox; j++) {
            // if (!pValid[j]) continue;
            int diff_cx = abs(vecBoxes[i].cx - vecQuaBoxes[j].cx);
            int diff_cy = abs(vecBoxes[i].cy - vecQuaBoxes[j].cy);
            if (diff_cx <= 5 && diff_cy <= 5) {
                nMatch = j;
                pValid[j] = 0;
                break;
            }
            else if (diff_cx > 50 || diff_cy > 50) {
                continue;
            }
            else {
                int* lbox = &pDetBoxData[i<<2];
                int* rbox = &pQuaBoxData[j<<2];
                int interBox[] = {
                    std::max(lbox[0], rbox[0]),
                    std::max(lbox[1], rbox[1]),
                    std::min(lbox[2], rbox[2]),
                    std::min(lbox[3], rbox[3])
                };
                if (interBox[0] >= interBox[2] || interBox[1] >= interBox[3])
                    continue;
                int interArea = (interBox[3] - interBox[1]) * (interBox[2] - interBox[0]);
                if (interArea > (vecBoxes[i].bh*vecBoxes[i].bw + vecQuaBoxes[j].bh*vecQuaBoxes[j].bw - interArea) * m_IOUThresh) {
                    nMatch = j;
                    pValid[j] = 0;
                    break;
                }
            }
        }
        if (nMatch == -1) { // 全选算法存在遗漏
            vecBoxes[i].ex_info[0] = -1;
        }
        else { // 色选框匹配到形选框
            vecBoxes[i].ex_info[0] = vecQuaBoxes[nMatch].ex_info[0];
            vecBoxes[i].ex_info[1] = vecQuaBoxes[nMatch].ex_info[1];
        }
    }

    for (int i=0; i<len_quaBox; i++) {
        if (pValid[i]) { // 未匹配的形选框
            vecBoxes.emplace_back(vecQuaBoxes[i]);
        }
    }

    // 去除过滤类别
    for (int i=vecBoxes.size()-1; i>=0; i--) {
        for (int ignore_cls: g_xs_ignore_cls) {
            if (vecBoxes[i].label == ignore_cls) {
                vecBoxes.erase(vecBoxes.begin()+i);
            }
        }
    }

    delete[] pValid;
    delete[] pDetBoxData;
    delete[] pQuaBoxData;
}

void DL_CUSTOM_N::Kuihua_XSTX::setParam(SET_PARAM type, float const * const value, int size) {
    if (size == 1) {
        Detection::setParam(type, value, size);
        m_qModel->setParam(type, value, size);
    }
    else if (size > 1) { // 设置 得分阈值等与类别相关的参数
        if (size == m_nClasses+1) {
            printf("xstx: update cls threshold\n");
            long long value_addr = reinterpret_cast<long long>(value);
            float* pValue = reinterpret_cast<float*>(value_addr);
            g_xs_ignore_cls.clear();
            for (int i=0; i<g_xs_ignore_index.size(); i++) {
                int ignore_cls = g_xs_ignore_index[i];
                if (pValue[ignore_cls] == 1.0) { // 屏幕上没有勾选该类别
                    pValue[ignore_cls] = 0.1;
                    g_xs_ignore_cls.emplace_back(ignore_cls);
                    printf("xs ignore cls: %s\n", m_labels[ignore_cls].c_str());
                }
            }
        }
        Detection::setParam(type, (float const * const)&value[1], size-1); 
        m_qModel->setParam(type, (float const * const)&value[0], 1);
    }
    else {
        printf("Kuihua_xstx set param failed: %d\n", static_cast<int>(type));
    }
}


const void* DL_CUSTOM_N::Kuihua_XSTX::getParam(GET_PARAM type) {
    if (type == GET_PARAM::DET_NCLASS) {
        return &g_nClassses;
    } 
    return Detection::getParam(type);
}