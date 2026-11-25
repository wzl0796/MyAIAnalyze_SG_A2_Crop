#include "AIBase.h"

float sigmoid(double x) {
    return static_cast<float>(1. / (1 + exp(-x)));
}

float inv_sigmoid(double x) {
    if (x <= 0) x = 0.00001;
    if (x >= 1) x = 0.99999;
    return static_cast<float>( log(x / (1. - x)) );
}

AI_BASE::AI_BASE(std::string model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig): m_sModelPath(model_path), m_mapConfig(mapConfig) {
    printf("AI_Base model_path:%s\n", model_path.c_str());
    m_Snpe = nullptr;

    // get Model Nodes
    std::vector<std::string> out_tensors = m_mapConfig.at(std::string(CONFIG_K_OUTNODES));
    m_sModelType = m_mapConfig.at(std::string(CONFIG_K_MODELTYPE))[0];
    std::vector<std::string> in_tensors = m_mapConfig.at(std::string(CONFIG_K_INODES));

    // init SNPE
    zdl::DlSystem::Version_t Version = zdl::SNPE::SNPEFactory::getLibraryVersion();
    std::cout << "SNPE Version: " << Version.asString().c_str() << std::endl; //Print Version number

    zdl::DlSystem::Runtime_t runtime = zdl::DlSystem::Runtime_t::DSP;
    if (!zdl::SNPE::SNPEFactory::isRuntimeAvailable(runtime))
    {
        std::cerr << "ERROR: DSP runtime is not available !" << std::endl;
        return;
    }

    uint8_t* dlc_buffer = new uint8_t[MAX_MODEL_FILE_SIZE];
    memset(dlc_buffer, 0, MAX_MODEL_FILE_SIZE);
    int dlc_len = read_encrypted_file(m_sModelPath.c_str(), (char*)(&dlc_buffer[0]), MAX_MODEL_FILE_SIZE);
    if (dlc_len <= 0) {
        printf("Open dlc file failed: %s\n", m_sModelPath.c_str());
    }
    std::unique_ptr<zdl::DlContainer::IDlContainer> container = zdl::DlContainer::IDlContainer::open(dlc_buffer, dlc_len);
    if (container == nullptr)
    {
       std::cerr << "ERROR: failed to open the model file.\n" << std::endl;
       return;
    }

    zdl::SNPE::SNPEBuilder snpeBuilder(container.get());
    for (auto &t : out_tensors) {
        m_outTensors.append(t.c_str());
    }

    zdl::DlSystem::RuntimeList runtimeList;
    runtimeList.add(runtime);

    if (m_Snpe == nullptr) {
        m_Snpe = snpeBuilder.setOutputTensors(m_outTensors)
                        .setRuntimeProcessorOrder(runtimeList)
                        .setUseUserSuppliedBuffers(true)
                        .setPerformanceProfile(zdl::DlSystem::PerformanceProfile_t::BURST)
                        .setInitCacheMode(false)
                        .build();
    } 
    else {
        printf("Model already existed!\n");
    }

    if (m_Snpe == nullptr)
    {
        std::cerr << "ERROR: failed to build SNPE object." << std::endl;
        return;
    }

    zdl::DlSystem::Optional<zdl::DlSystem::TensorShape> op_shape = m_Snpe->getInputDimensions();
    if (op_shape) {
        const zdl::DlSystem::Dimension* pInputDims = (op_shape.operator->()).getDimensions();
        m_nBatchSize = pInputDims[0];
        m_nInHeight = pInputDims[1];
        m_nInWidth = pInputDims[2];
        m_nInDepth = pInputDims[3];
        printf("input shape: %lu %lu %lu %lu\n", pInputDims[0], pInputDims[1], pInputDims[2], pInputDims[3]);
    }
    else {
        printf("failed to get input dimensions\n");
        releaseSNPE();
    }

    createOutputBufferMap(m_OutputMap, m_ApplicationOutputBuffers, m_SnpeUserBackedOutputBuffers, m_Snpe, true, 8);
    createInputBufferMap(m_InputMap, m_ApplicationInputBuffers, m_SnpeUserBackedInputBuffers, m_Snpe, true, true, 8);
    
    m_ImgSize = m_nInHeight * m_nInWidth * m_nInDepth;

    // 默认只有一个输入节点
    const char* in_node = in_tensors[0].c_str();
    m_ApplicationInputBuffers.at(in_node).resize(m_ImgSize);
    m_pInputData = m_ApplicationInputBuffers.at(in_node).data();

    //usb buffer
    m_bUseInputBuffer = false;
    if (mapConfig[CONFIG_K_INPUTBUFFER].size() > 0) {
        if (mapConfig[CONFIG_K_INPUTBUFFER][0].compare(CONFIG_OPTION_YES) == 0) {
            printf("Use input buffer\n");
            m_bUseInputBuffer = true;
            m_nReadBufIndex = 0;
            int nSingleBufSize = m_nInHeight * m_nInWidth * m_nInDepth;
            for (int i=0; i<MAX_NEWDATA_BUFFER_NUM; i++) {
                m_pNewDataBuffer[i] = (uint8_t*)malloc(nSingleBufSize * sizeof(uint8_t));
                memset(m_pNewDataBuffer[i], 0, nSingleBufSize);
            }
            m_nNewRows = 0;
            m_nCrossRows = 0;
        }
    }

    // 解析labels
    size_t index = model_path.find_last_of('/');
    std::string label_path;
    if (index == std::string::npos) {
        label_path = "./labels";
    }
    else {
        label_path = get_sub_string(model_path, 0, (unsigned int)index) + "/labels";
    }
    printf("target label path: %s\n", label_path.c_str());
    char label_content[2048];
    memset(label_content, 0, 2048);
    int len = read_encrypted_file(label_path.c_str(), label_content, 2048);
    if (len >= 0) {
        std::vector<std::string> cls_names;
        split(cls_names, std::string(label_content), ' ', true);
        printf("labels: ");
        for (std::string name_pair: cls_names) {
            std::vector<std::string> names;
            split(names, name_pair, '/', true);
            if (names.size() == 2) {
                m_labels.emplace_back(names[1]);
                printf("%s ", names[1].c_str());
            }
        }
        printf("\n");
    }


    printf("Basic model loading successfully\n");
    fflush(0);
    delete[] dlc_buffer;
}

AI_BASE::~AI_BASE(){
    if (m_Snpe != nullptr) {
        releaseSNPE();
    }
    if (m_bUseInputBuffer) {
        for (int i=0; i<MAX_NEWDATA_BUFFER_NUM; i++) {
            free(m_pNewDataBuffer[i]);
        }
    }
    printf("Basic model released\n");
    fflush(0);
}

void AI_BASE::releaseSNPE(){
    if (m_Snpe != nullptr) {
        m_Snpe.reset();
        m_Snpe.release();
        m_Snpe = nullptr;
    }
}

bool AI_BASE::isAvailable() {
    if (m_Snpe == nullptr) return false;
    if (!zdl::SNPE::SNPEFactory::isRuntimeAvailable(zdl::DlSystem::Runtime_t::DSP)) return false;
    return true;
}

void AI_BASE::setParam(SET_PARAM type, float const * const value, int size) {
    if (type == SET_PARAM::IMG_CROSSROWS) {
        m_nCrossRows = static_cast<int>(*value);
        m_nInputNewDataSize = m_nInWidth * (m_nNewRows + m_nCrossRows) * m_nInDepth;
        printf("Set cross rows successfullt\n");
    }
    else if (type == SET_PARAM::IMG_NEWROWS) {
        m_nNewRows = static_cast<int>(*value);
        m_nInputNewDataSize = m_nInWidth * (m_nNewRows + m_nCrossRows) * m_nInDepth;
        printf("Set new rows successfullt\n");
    }
    else {
        printf("%s::%s Failed to set param(id:%d), it is not supported yet !\n", typeid(*this).name(), __func__, static_cast<int>(type));
    }
}

const void* AI_BASE::getParam(GET_PARAM type) {
    if (type == GET_PARAM::IMG_NEWROWS) {
        return &m_nNewRows;
    }
    else if (type == GET_PARAM::IMG_CROSSROWS) {
        return &m_nCrossRows;
    }
    else if (type == GET_PARAM::USE_INPUT_BUFFER) {
        return &m_bUseInputBuffer;
    }
    printf("%s::%s Failed to get param(id:%d), it is not supported yet !\n", typeid(*this).name(), __func__, static_cast<int>(type));
    return nullptr;
}

// only for test, m_ImgSize may be larger than input size.
void AI_BASE::doPreProcess(unsigned char* pData) {
    if (m_bUseInputBuffer) {
        printf("m_bUseInputBuffer is true \n");
        memcpy(getInputPointer(), pData, m_nInputNewDataSize);
    }
    else {
        printf("m_bUseInputBuffer is false \n");
        printf("m_ImgSize %d\n", m_ImgSize);
        memcpy(getInputPointer(), pData, m_ImgSize);
    }
}
void AI_BASE::doPreProcess(cv::Mat& srcMat) {
    if (m_bUseInputBuffer) {
        printf("m_bUseInputBuffer is true \n");
        memcpy(getInputPointer(), srcMat.data, m_nInputNewDataSize);
    }
    else {
        memcpy(getInputPointer(), srcMat.data, m_ImgSize);
    }
}

bool AI_BASE::doInference() {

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

void AI_BASE::doPostProcessBox(std::vector<BBox> &vecBoxes) { //主要负责后处理逻辑，不涉及具体细节
    printf("%s::%s not supported !\n", typeid(*this).name(), __func__);
}

cv::Mat AI_BASE::doPostProcessMat() {
    printf("%s::%s not supported !\n", typeid(*this).name(), __func__);
    cv::Mat mat(1, 1, CV_8UC1);
    return mat;
}

void AI_BASE::doPostProcessVecBoxMat(std::vector<BBox> &vecBox, std::vector<cv::Mat> &vecMat) {
    printf("%s::%s not supported !\n", typeid(*this).name(), __func__);
}
