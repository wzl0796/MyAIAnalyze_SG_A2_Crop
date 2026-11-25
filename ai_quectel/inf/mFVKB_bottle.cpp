//
// Created by 04123 on 2024/12/18.
//

#include "mFVKB_bottle.h"
#include "../AI/DL/MyUtils.h"

#define Q_OS_UNIX
#ifdef Q_OS_UNIX

//#define PRINT_LOG 1  // 是否打印日志：生产环境设置为0；测试环境设置为1，否则不绘制高光谱结果

#define MAX_MODEL_FILE_SIZE 30*1024*1024 // 模型文件最大字节数

Infra::Infra(const std::string &fg_model_path, const std::string &bk_model_path, const char* config_path) //导入模型参数
{
//    readJson(config_path);
    set_m3_model_type_and_paths_from_files(fg_model_path, bk_model_path);
    load_models();
    cout << "bottle init.." << endl;
}



void Infra::set_m3_model_type_and_paths_from_files(const std::string &fg_model_path, const std::string &bk_model_path) {
    std::unordered_map <std::string, std::string> file_map;


    std::string fg_filename = fg_model_path.substr(fg_model_path.find_last_of("/")+1);
    file_map[fg_filename] = fg_model_path;
    std::string bk_filename = bk_model_path.substr(bk_model_path.find_last_of("/")+1);
    file_map[bk_filename] = bk_model_path;
    // 定义匹配规则（模型类型 & 所需文件名）

    std::vector < std::pair < int, std::vector < std::string>>> rules = {
            {enum_m3_model_type::GGP_LR,     {"lr_model",  "lr_bk_model"}},
            {enum_m3_model_type::GGP_LR,     {"lm1.my",    "lm2.my"}},
            {enum_m3_model_type::GGP_MLP,    {"mlp_model", "mlp_bk_model"}},
            {enum_m3_model_type::GGP_MLP,    {"mm1.my",    "mm2.my"}},
            {enum_m3_model_type::GGP_LR_MLP, {"mlp_model", "lr_bk_model"}},
            {enum_m3_model_type::GGP_LR_MLP, {"mm1.my",    "lm2.my"}},
            {enum_m3_model_type::ZIWAI,      {"mzw_lr1",    "mzw_lr2"}},
            {enum_m3_model_type::ZIWAI,      {"mzw.my",     "mzw2.my"}}
    };


    for (const auto& p/*[model_type, filenames]*/ : rules) {
        int model_type = p.first;
        std::vector < std::string> filenames = p.second;

        int match = 0;
        std::vector <std::string> paths = {"", ""};

        for(const auto& file/*[filename, filepath]*/ : file_map){
            std::string filename = file.first;
            std::string filepath = file.second;

            if( filename.find(filenames[0]) != std::string::npos) {
                paths[0] = file_map[filename];
                match += 1;
            }
            if( filename.find(filenames[1]) != std::string::npos) {
                paths[1] = file_map[filename];
                match += 1;
            }
        }

    

        if (match == 2) {
            _m3_model_type = model_type;
            _file_m3_material_path = paths[0];
            _file_m3_bk_path = paths[1];
            break;
        }

    }
	//cout << _m3_model_type << " " << _file_m3_material_path << " " << _file_m3_bk_path << endl;


}

// 模型参数导入
void Infra::load_models() {

    if (_m3_model_type == enum_m3_model_type::GGP_LR || _m3_model_type == enum_m3_model_type::ZIWAI) {
        load_models_with_lr(_file_m3_material_path, _file_m3_bk_path);
    } else if (_m3_model_type == enum_m3_model_type::GGP_MLP) {
        load_models_with_mlp(_file_m3_material_path, _file_m3_bk_path);
    } else if (_m3_model_type == enum_m3_model_type::GGP_LR_MLP) {
        load_models_with_lr_mlp(_file_m3_material_path, _file_m3_bk_path);
    }
}

void Infra::load_models_with_lr(std::string dir_m3_material_path, std::string dir_m3_bk_path) {
    // 载入lr_model
    uint8_t *lr_model_buffer = new uint8_t[MAX_MODEL_FILE_SIZE];
    memset(lr_model_buffer, 0, MAX_MODEL_FILE_SIZE);
    int lr_model_len = read_encrypted_file(dir_m3_material_path.c_str(), (char *) (&lr_model_buffer[0]),
                                           MAX_MODEL_FILE_SIZE);
    if (lr_model_len <= 0) {
        std::cout << "[load_basic_models] Error: Open file failed\n" << dir_m3_material_path << std::endl;
        delete[] lr_model_buffer;
        return;
    }
    std::string lr_model_str(reinterpret_cast<char *>(lr_model_buffer), lr_model_len);
    std::istringstream lr_model_iss(lr_model_str);
    std::string line;

    // 注意，由于上位机在开机时调用set_common_params，默认为6通道，如果这里使用_n_channels，将按6通道加载模型。
    // 12通道下会出错。因此，这里的通道改为自适应获取。
    int n_channel = 0;
    if (std::getline(lr_model_iss, line)) {
        std::istringstream line_stream(line);
        float temp;
        while (line_stream >> temp) {
            n_channel++;
        }
    }
    n_channel -= 3;

    int line_count = 1;
    while (std::getline(lr_model_iss, line)) {
        line_count++;
    }

    lr_model_iss.clear();
    lr_model_iss.seekg(0, std::ios::beg);

    int n_class_num = 0;
    for (int i = 1; i < 15; i++) {
        if (i * (i - 1) == line_count * 2) {
            n_class_num = i;
            break;
        }
    }
    set_class_num_with_lr(n_class_num);

#if DEBUG_LEVEL1
    std::cout << "[load_basic_models] CLASS_NUM=" << CLASS_NUM << std::endl;
#endif

    for (int i = 0; i < MODEL_NUM; i++) {
        for (int j = 0; j < n_channel + 3; j++) {
            lr_model_iss >> model_param.model[i][j];
        }
#if DEBUG_LEVEL1
        for (int j = 0; j < n_channel + 3; j++) {
            std::cout << model_param.model[i][j] << " ";
        }
        std::cout << std::endl;
#endif
    }
    delete[] lr_model_buffer;


    // 载入lr_bk_model
    uint8_t *lr_bk_model_buffer = new uint8_t[MAX_MODEL_FILE_SIZE];
    memset(lr_bk_model_buffer, 0, MAX_MODEL_FILE_SIZE);
    int lr_bk_model_len = read_encrypted_file(dir_m3_bk_path.c_str(), (char *) (&lr_bk_model_buffer[0]),
                                              MAX_MODEL_FILE_SIZE);
    if (lr_bk_model_len <= 0) {
        std::cout << "[load_basic_models] Error: Open file failed\n" << dir_m3_bk_path << std::endl;
        delete[] lr_bk_model_buffer;
        return;
    }
    std::string lr_bk_model_str(reinterpret_cast<char *>(lr_bk_model_buffer), lr_bk_model_len);
    std::istringstream lr_bk_model_iss(lr_bk_model_str);


    for (int j = 0; j < n_channel + 2; j++) {
        lr_bk_model_iss >> model_param.bk_model[j];
    }
#if DEBUG_LEVEL1
    for (int j = 0; j < n_channel + 2; j++) {
        std::cout << model_param.bk_model[j] << " ";
    }
    std::cout << std::endl;
#endif

    delete[] lr_bk_model_buffer;


}

// 模型参数导入
void Infra::load_models_with_mlp(std::string dir_m3_material_path, std::string dir_m3_bk_path) {
    // 载入mlp_model
    uint8_t *mlp_model_buffer = new uint8_t[MAX_MODEL_FILE_SIZE];
    memset(mlp_model_buffer, 0, MAX_MODEL_FILE_SIZE);
    int mlp_model_len = read_encrypted_file(dir_m3_material_path.c_str(), (char *) (&mlp_model_buffer[0]),
                                            MAX_MODEL_FILE_SIZE);
    if (mlp_model_len <= 0) {
        std::cout << "[load_basic_models] Error: Open file failed\n" << dir_m3_material_path << std::endl;
        delete[] mlp_model_buffer;
        return;
    }
    std::string mlp_model_str(reinterpret_cast<char *>(mlp_model_buffer), mlp_model_len);
    std::istringstream mlp_model_iss(mlp_model_str);
    std::string line;

    int n_channel = 0;
    if (std::getline(mlp_model_iss, line)) {
        std::istringstream line_stream(line);
        float temp;
        while (line_stream >> temp) {
            n_channel++;
        }
    }
    n_channel -= 1;  // 偏置占一位

    int line_count = 1;
    while (std::getline(mlp_model_iss, line)) {
        line_count++;
    }

    mlp_model_iss.clear();
    mlp_model_iss.seekg(0, std::ios::beg);

    int n_class_num = line_count - HIDEN_NODE_NUM;
    set_class_num_with_mlp(n_class_num);

#if DEBUG_LEVEL1
    std::cout << "[load_basic_models] CLASS_NUM=" << CLASS_NUM << std::endl;
#endif

    for (int i = 0; i < HIDEN_NODE_NUM; i++) {
        for (int j = 0; j < n_channel + 1; j++) {
            mlp_model_iss >> model_param.model_layer1[i][j];
        }
#if DEBUG_LEVEL1
        for (int j = 0; j < n_channel + 1; j++) {
            std::cout << model_param.model_layer1[i][j] << " ";
        }
        std::cout << std::endl;
#endif
    }
    for (int i = 0; i < CLASS_NUM; i++) {
        for (int j = 0; j < HIDEN_NODE_NUM + 1; j++) {
            mlp_model_iss >> model_param.model_layer2[i][j];
        }
#if DEBUG_LEVEL1
        for(int j = 0; j < HIDEN_NODE_NUM + 1; j++){
            std::cout << model_param.model_layer2[i][j] << " ";
        }
        std::cout << std::endl;
#endif
    }
    delete[] mlp_model_buffer;


    // 载入mlp_bk_model
    uint8_t *mlp_bk_model_buffer = new uint8_t[MAX_MODEL_FILE_SIZE];
    memset(mlp_bk_model_buffer, 0, MAX_MODEL_FILE_SIZE);
    int mlp_bk_model_len = read_encrypted_file(dir_m3_bk_path.c_str(), (char *) (&mlp_bk_model_buffer[0]),
                                               MAX_MODEL_FILE_SIZE);
    if (mlp_bk_model_len <= 0) {
        std::cout << "[load_basic_models] Error: Open file failed\n" << dir_m3_bk_path << std::endl;
        delete[] mlp_bk_model_buffer;
        return;
    }
    std::string mlp_bk_model_str(reinterpret_cast<char *>(mlp_bk_model_buffer), mlp_bk_model_len);
    std::istringstream mlp_bk_model_iss(mlp_bk_model_str);

    line_count = 0;
    while (std::getline(mlp_bk_model_iss, line)) {
        line_count++;
    }

    mlp_bk_model_iss.clear();
    mlp_bk_model_iss.seekg(0, std::ios::beg);
    HIDEN_NODE_NUM_BK = line_count - 2;
//std::cout << "HIDEN_NODE_NUM_BK " << HIDEN_NODE_NUM_BK << std::endl;
    for (int i = 0; i < HIDEN_NODE_NUM_BK; i++) {
        for (int j = 0; j < n_channel + 1; j++) {
            mlp_bk_model_iss >> model_param.bk_model_layer1[i][j];
        }
#if DEBUG_LEVEL1
        for (int j = 0; j < n_channel + 1; j++) {
            std::cout << model_param.bk_model_layer1[i][j] << " ";
        }
        std::cout << std::endl;
#endif
    }
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < HIDEN_NODE_NUM_BK + 1; j++) {
            mlp_bk_model_iss >> model_param.bk_model_layer2[i][j];
        }
#if DEBUG_LEVEL1
        for(int j = 0; j < HIDEN_NODE_NUM_BK + 1; j++){
            std::cout << model_param.bk_model_layer2[i][j] << " ";
        }
        std::cout << std::endl;
#endif
    }
    delete[] mlp_bk_model_buffer;


}

// 模型参数导入
void Infra::load_models_with_lr_mlp(std::string dir_m3_material_path, std::string dir_m3_bk_path) {
    // 载入mlp_model
    uint8_t *mlp_model_buffer = new uint8_t[MAX_MODEL_FILE_SIZE];
    memset(mlp_model_buffer, 0, MAX_MODEL_FILE_SIZE);
    int mlp_model_len = read_encrypted_file(dir_m3_material_path.c_str(), (char *) (&mlp_model_buffer[0]),
                                            MAX_MODEL_FILE_SIZE);
    if (mlp_model_len <= 0) {
        std::cout << "[load_basic_models] Error: Open file failed\n" << dir_m3_material_path << std::endl;
        delete[] mlp_model_buffer;
        return;
    }
    std::string mlp_model_str(reinterpret_cast<char *>(mlp_model_buffer), mlp_model_len);
    std::istringstream mlp_model_iss(mlp_model_str);
    std::string line;

    int n_channel = 0;
    if (std::getline(mlp_model_iss, line)) {
        std::istringstream line_stream(line);
        float temp;
        while (line_stream >> temp) {
            n_channel++;
        }
    }
    n_channel -= 1;  // 偏置占一位

    int line_count = 1;
    while (std::getline(mlp_model_iss, line)) {
        line_count++;
    }

    mlp_model_iss.clear();
    mlp_model_iss.seekg(0, std::ios::beg);

    int n_class_num = line_count - HIDEN_NODE_NUM;
    set_class_num_with_mlp(n_class_num);

#if DEBUG_LEVEL1
    std::cout << "[load_basic_models] CLASS_NUM=" << CLASS_NUM << std::endl;
#endif

    for (int i = 0; i < HIDEN_NODE_NUM; i++) {
        for (int j = 0; j < n_channel + 1; j++) {
            mlp_model_iss >> model_param.model_layer1[i][j];
        }
#if DEBUG_LEVEL1
        for (int j = 0; j < n_channel + 1; j++) {
            std::cout << model_param.model_layer1[i][j] << " ";
        }
        std::cout << std::endl;
#endif
    }
    for (int i = 0; i < CLASS_NUM; i++) {
        for (int j = 0; j < HIDEN_NODE_NUM + 1; j++) {
            mlp_model_iss >> model_param.model_layer2[i][j];
        }
#if DEBUG_LEVEL1
        for(int j = 0; j < HIDEN_NODE_NUM + 1; j++){
            std::cout << model_param.model_layer2[i][j] << " ";
        }
        std::cout << std::endl;
#endif
    }
    delete[] mlp_model_buffer;


    // 载入lr_bk_model
    uint8_t *lr_bk_model_buffer = new uint8_t[MAX_MODEL_FILE_SIZE];
    memset(lr_bk_model_buffer, 0, MAX_MODEL_FILE_SIZE);
    int lr_bk_model_len = read_encrypted_file(dir_m3_bk_path.c_str(), (char *) (&lr_bk_model_buffer[0]),
                                              MAX_MODEL_FILE_SIZE);
    if (lr_bk_model_len <= 0) {
        std::cout << "[load_basic_models] Error: Open file failed\n" << dir_m3_bk_path << std::endl;
        delete[] lr_bk_model_buffer;
        return;
    }
    std::string lr_bk_model_str(reinterpret_cast<char *>(lr_bk_model_buffer), lr_bk_model_len);
    std::istringstream lr_bk_model_iss(lr_bk_model_str);


    for (int j = 0; j < n_channel + 2; j++) {
        lr_bk_model_iss >> model_param.bk_model[j];
    }
#if DEBUG_LEVEL1
    for (int j = 0; j < n_channel + 2; j++) {
        std::cout << model_param.bk_model[j] << " ";
    }
    std::cout << std::endl;
#endif

    delete[] lr_bk_model_buffer;

}


void Infra::set_class_num_with_lr(const int n_class_num) {
    CLASS_NUM = n_class_num;
    MODEL_NUM = CLASS_NUM * (CLASS_NUM - 1) / 2;
    for (int i = 0; i < CLASS_NUM; i++) {
        class_label[i] = i + 1;
        lingmindu[i] = 1;
    }
}

void Infra::set_class_num_with_mlp(const int n_class_num) {
    CLASS_NUM = n_class_num;
    for (int i = 0; i < CLASS_NUM; i++) {
        class_label[i] = i + 1;
    }
    printf("n_class_num: %d \n", n_class_num);
}

//std::vector<int> Infra::BottleReg(const cv::Mat &ori_img1, const cv::Mat &ori_img2, const cv::Mat &ori_img3, const cv::Mat &ori_img4, //识别结果图像
//                                  int start_pix, int end_pix,//起始和终止相元
//                                  float(&fpet_thr)[30], //PET对应各类别参数
//                                  bool(&blabels)[30], //标签使能
//                                  int ndel_area, //删除的小连通域
//                                  int nrlh_thr,
//                                  int nyg_thr,
//                                  cv::Mat &output_img,//
//                                  std::vector<DetectRes> &detect_boxes,//目标信息
//                                  int *outputarea,
//                                  int *outputnum,
//                                  int int_h,
//                                  int int_w,
//                                  const vector<float>& vector_pure_thr)
//{
//    Mat bin_img;
//    //SeparateBackground(ori_img1, ori_img2, bin_img);
//    Mat reg_img;
//    if (_m3_model_type == enum_m3_model_type::ZIWAI) {
//        ModelInfer_ZW(ori_img1, ori_img2, start_pix, end_pix, bin_img, reg_img, detect_boxes);
//    }
//    else if (_m3_model_type == enum_m3_model_type::GGP_LR){
//        ModelInfer_LR(ori_img1, ori_img2, ori_img3, ori_img4, start_pix, end_pix, bin_img, reg_img, detect_boxes);
//    }
//    else if (_m3_model_type == enum_m3_model_type::GGP_MLP){
//        ModelInfer_MLP(ori_img1, ori_img2, ori_img3, ori_img4, start_pix, end_pix, bin_img, reg_img, detect_boxes);
//    }
//    else if (_m3_model_type == enum_m3_model_type::GGP_LR_MLP){
//        ModelInfer_LR_MLP(ori_img1, ori_img2, ori_img3, ori_img4, start_pix, end_pix, bin_img, reg_img, detect_boxes);
//    }

//    /*imwrite("bin_img.png", bin_img);

//    Mat color_img;
//    LabelColor(reg_img, color_img);
//    imwrite("binreg_img_img.png", reg_img);*/
//    if(int_h * int_w == 0){
//        std::vector<int> hyper_classes = PostProcess(ori_img1, reg_img, bin_img, fpet_thr, ndel_area, nrlh_thr, nyg_thr, output_img, detect_boxes, outputarea, outputnum);
//        for (int i = 0; i <30; i++){
//            if (!blabels[i]){
//                outputarea[i] = 0;
//            }
//        }
//        return hyper_classes;
//    } else{
//        Mat rst_img;
//        RegPure(reg_img, rst_img, int_h, int_w, vector_pure_thr);
//        std::vector<int> hyper_classes = PostProcess(ori_img1, rst_img, bin_img, fpet_thr, ndel_area, nrlh_thr, nyg_thr, output_img, detect_boxes, outputarea, outputnum);
//        return hyper_classes;
//    }
//}

void Infra::_MyRiceReg(const cv::Mat &ori_img1, const cv::Mat &ori_img2, //识别结果图像
                                  int start_pix, int end_pix,//起始和终止相元
                                  cv::Mat &bin_img, //二值化图像
                                  cv::Mat &output_img,//
                                  int *outputarea){
    Mat reg_img;
    ModelInfer_Rice(ori_img1, ori_img2, start_pix, end_pix, bin_img, reg_img);

    //test
    /*imwrite("bin_img.png", bin_img);
    Mat color_img;
    LabelColor(reg_img, color_img);
    imwrite("binreg_img_img.png", reg_img);*/
    std::vector<int> hyper_classes = PostProcessForRice(ori_img1, reg_img, bin_img, output_img, outputarea);

}

//void Infra::ModelInfer_ZW(const cv::Mat &img1, const cv::Mat &img2,//识别结果图像
//                       int start_pix, int end_pix,//起始和终止相元
//                       cv::Mat &bin_img, //二值化图像
//                       cv::Mat &reg_img, std::vector<DetectRes> &detect_boxes // 瓶身位置
//) {
//    cv::Mat ori_img1, ori_img2, ori_img3, ori_img4;
//    int tmp_row = img1.rows;
//    int tmp_col = img1.cols;
//    cv::resize(img1, ori_img1, cv::Size(tmp_col / 2, tmp_row / 2));
//    cv::resize(img2, ori_img2, cv::Size(tmp_col / 2, tmp_row / 2));
//    start_pix = start_pix / 2;
//    end_pix = end_pix / 2;

//    int img_row = ori_img1.rows;
//    int img_col = ori_img1.cols;
//    bin_img = cv::Mat::zeros(img_row, img_col, CV_8UC1);
//    reg_img = cv::Mat::zeros(img_row, img_col, CV_8UC1);
//    unsigned short pix[6];
//    for (DetectRes rect: detect_boxes) {  // 只预测检测框内的点。检测框外的点全部预测为0，即背景。
//        int rect_x_top_left = start_pix;
//        int rect_y_top_left = 1;
//        int rect_x_bottom_right = end_pix - 1;
//        int rect_y_bottom_right = ori_img1.rows;

//        for (int i = rect_y_top_left; i < rect_y_bottom_right + 1; i++) {
//            if (i == img_row) {
//                break;
//            }
//            const unsigned char *color_ptr1 = ori_img1.ptr<unsigned char>(i);
//            const unsigned char *color_ptr2 = ori_img2.ptr<unsigned char>(i);

//            uchar *reg_ptr = reg_img.ptr<uchar>(i);
//            uchar *bin_ptr = bin_img.ptr<uchar>(i);
//            for (int j = rect_x_top_left; j < rect_x_bottom_right + 1; j++) {
//                if (j == img_col) {
//                    break;
//                }

//                if (bin_ptr[j] == UNKNOWN_PIXEL) {
//                    unsigned short a0 = color_ptr1[3 * j];
//                    unsigned short a1 = color_ptr1[3 * j + 1];
//                    unsigned short a2 = color_ptr1[3 * j + 2];
//                    unsigned short a3 = color_ptr2[3 * j];
//                    unsigned short a4 = color_ptr2[3 * j + 1];
//                    unsigned short a5 = color_ptr2[3 * j + 2];

//                    float y =
//                            a0 * model_param.bk_model[0] + a1 * model_param.bk_model[1] + a2 * model_param.bk_model[2] +
//                            a3 * model_param.bk_model[3] + a4 * model_param.bk_model[4] + a5 * model_param.bk_model[5] +
//                            model_param.bk_model[6];
//                    if (y > model_param.bk_model[7]) {
//                        bin_ptr[j] = BOTTLE_PIXEL;  // 物料点
//                    } else {
//                        bin_ptr[j] = BK_PIXEL;  // 背景点
//                    }
//                }

//                if (i % 2 == 0 || j % 2 == 0) {
//                    continue;
//                }
//                else {
//                    if (bin_ptr[j] == BOTTLE_PIXEL)  //如果是物料点，则把六通道的值合并
//                    {
//                        for (int k = 0; k < 3; k++) {
//                            pix[k] = color_ptr1[3 * j + k];
//                            //                        std::cout << "color_ptr1 pix[k]=" << pix[k] << " " << std::endl;
//                        }
//                        for (int k = 3; k < 6; k++) {
//                            pix[k] = color_ptr2[3 * j + k - 3];
//                            //                        std::cout << "color_ptr2 pix[k]=" << pix[k] << " " << std::endl;
//                        }

//                        reg_ptr[j] = PixPredict_ZW(pix);

//                        //紫外中老化与正常片处理，正常片和荧光处理
//                        if (_m3_model_type == enum_m3_model_type::ZIWAI) {
//                            int ng = color_ptr1[3 * j + 1];
//                            int nb = color_ptr1[3 * j + 2];
//                            float fgb = 100.0 * ng / (ng + nb);
//                            //正常置为老化
//                            /*if (reg_ptr[j] == 3 && fgb > 30.0)
//                            {
//                                reg_ptr[j] = 1;
//                            }*/
//                            //荧光置为正常
//                            if (reg_ptr[j] == 2 && nb < 150)
//                            {
//                                reg_ptr[j] = 3;
//                            }
//                        }
//                    }
//                }
//            }
//        }
//    }

//    //紫外需根据连通域二次扣背景处理
//    cv::Mat bw_img;
//    MyZWBinary(ori_img1, bin_img, bw_img);
//    bin_img = bw_img;
//}

void Infra::ModelInfer_Rice(const cv::Mat &ori_img1, const cv::Mat &ori_img2,//识别结果图像
                          int start_pix, int end_pix,//起始和终止相元
                          const cv::Mat &bin_img, //二值化图像
                          cv::Mat &reg_img // 瓶身位置
) {
    int img_row = ori_img1.rows;
    int img_col = ori_img1.cols;
    reg_img = cv::Mat::zeros(img_row, img_col, CV_8UC1);
    unsigned short pix[6];
    int rect_x_top_left = start_pix;
    int rect_y_top_left = 1;
    int rect_x_bottom_right = end_pix - 1;
    int rect_y_bottom_right = ori_img1.rows;

    for (int i = rect_y_top_left; i < rect_y_bottom_right + 1; i++) {
        if (i == img_row) {
            break;
        }
        const uchar *color_ptr1 = ori_img1.ptr<uchar>(i);
        const uchar *color_ptr2 = ori_img2.ptr<uchar>(i);

        uchar *reg_ptr = reg_img.ptr<uchar>(i);
        const uchar *bin_ptr = bin_img.ptr<uchar>(i);
        for (int j = rect_x_top_left; j < rect_x_bottom_right + 1; j++) {
            if (j == img_col) {
                break;
            }

            if (bin_ptr[j] == BOTTLE_PIXEL)  //如果是物料点，则把六通道的值合并
            {
                for (int k = 0; k < 3; k++) {
                    pix[k] = color_ptr1[3 * j + k];
//                        std::cout << "color_ptr1 pix[k]=" << pix[k] << " " << std::endl;
                }
                for (int k = 3; k < 6; k++) {
                    pix[k] = color_ptr2[3 * j + k - 3];
//                        std::cout << "color_ptr2 pix[k]=" << pix[k] << " " << std::endl;
                }

                reg_ptr[j] = PixPredict_ZW(pix);
            }
        }
    }

}

//紫外需根据连通域二次扣背景处理
void Infra::MyZWBinary(const cv::Mat &ori_img, const cv::Mat &bin_img, cv::Mat &bw_img)
{
    // 参数初始化
    int nrow = ori_img.rows;
    int ncol = ori_img.cols;
    bw_img = Mat::zeros(nrow, ncol, CV_8UC1);
    Mat mat_element1 = getStructuringElement(MORPH_RECT, Size(5, 5));
    Mat mat_element2 = getStructuringElement(MORPH_RECT, Size(3, 3));

    //分离通道
    Mat blue_img;
    vector<Mat> channels;
    split(ori_img, channels);
    blue_img = channels[2];

    // 连通域分析
    Mat labels, stats, centroids;
    int numComponents = connectedComponentsWithStats(bin_img, labels, stats, centroids);
    for (int i = 1; i < numComponents; i++)
    {
        // 获取当前连通域的掩码
        Mat mask = (labels == i);
        Mat connectedComponent = blue_img.mul(mask);

        //计算均值
        float meanValue = mean(blue_img, connectedComponent)[0];
        //cout<< "蓝值分量灰度均值为:" << meanValue << endl;

        //如果属于荧光类别，则重新二值化
        if (meanValue > 80) {
            Mat domainMask = (blue_img > 40);

            //腐蚀
            Mat mat_bwimg = Mat::zeros(nrow, ncol, CV_8UC1);
            morphologyEx(domainMask, mat_bwimg, MORPH_ERODE, mat_element1);
            add(mat_bwimg, bw_img, bw_img, connectedComponent);
            //imwrite("result.png", bw_img);
        }
        else {
            //腐蚀
            Mat mat_bwimg = Mat::zeros(nrow, ncol, CV_8UC1);
            morphologyEx(connectedComponent, mat_bwimg, MORPH_ERODE, mat_element2);
            add(mat_bwimg, bw_img, bw_img, connectedComponent);
        }
    }

}

void Infra::set_ziwai_lh_thr(float ziwai_lh_thr) {
    _ziwai_lh_thr = ziwai_lh_thr;
}

void Infra::ModelInfer_LR(const cv::Mat &img1, const cv::Mat &img2, const cv::Mat &img3, const cv::Mat &img4,//识别结果图像
                       int start_pix, int end_pix,//起始和终止相元
                       cv::Mat &bin_img, //二值化图像
                       cv::Mat &reg_img, std::vector<DetectRes> &detect_boxes // 瓶身位置
) {
    cv::Mat ori_img1, ori_img2, ori_img3, ori_img4;
    ori_img1 = img1;
    ori_img2 = img2;
    ori_img3 = img3;
    ori_img4 = img4;

    int img_row = ori_img1.rows;
    int img_col = ori_img1.cols;
    bin_img = cv::Mat::zeros(img_row, img_col, CV_8UC1);
    reg_img = cv::Mat::zeros(img_row, img_col, CV_8UC1);
    unsigned short pix[12];
    for (DetectRes rect: detect_boxes) {  // 只预测检测框内的点。检测框外的点全部预测为0，即背景。
        int rect_x_top_left = start_pix;
        int rect_y_top_left = 0;
        int rect_x_bottom_right = end_pix - 1;
        int rect_y_bottom_right = ori_img1.rows;

        for (int i = rect_y_top_left; i < rect_y_bottom_right; i++) {
//            if (i == img_row) {
//                break;
//            }
            const unsigned char *color_ptr1 = ori_img1.ptr<unsigned char>(i);
            const unsigned char *color_ptr2 = ori_img2.ptr<unsigned char>(i);
            const unsigned char *color_ptr3 = ori_img3.ptr<unsigned char>(i);
            const unsigned char *color_ptr4 = ori_img4.ptr<unsigned char>(i);

            uchar *reg_ptr = reg_img.ptr<uchar>(i);
            uchar *bin_ptr = bin_img.ptr<uchar>(i);
            for (int j = rect_x_top_left; j < rect_x_bottom_right + 1; j++) {
                if (j == img_col) {
                    break;
                }

                if (bin_ptr[j] == UNKNOWN_PIXEL) {
                    unsigned short a0 = color_ptr1[3 * j];
                    unsigned short a1 = color_ptr1[3 * j + 1];
                    unsigned short a2 = color_ptr1[3 * j + 2];
                    unsigned short a3 = color_ptr2[3 * j];
                    unsigned short a4 = color_ptr2[3 * j + 1];
                    unsigned short a5 = color_ptr2[3 * j + 2];
                    unsigned short a6 = color_ptr3[3 * j];
                    unsigned short a7 = color_ptr3[3 * j + 1];
                    unsigned short a8 = color_ptr3[3 * j + 2];
                    unsigned short a9 = color_ptr4[3 * j];
                    unsigned short a10 = color_ptr4[3 * j + 1];
                    unsigned short a11 = color_ptr4[3 * j + 2];
                    float y =
                            a0 * model_param.bk_model[0] + a1 * model_param.bk_model[1] + a2 * model_param.bk_model[2] +
                            a3 * model_param.bk_model[3] + a4 * model_param.bk_model[4] + a5 * model_param.bk_model[5] +
                            a6 * model_param.bk_model[6] + a7 * model_param.bk_model[7] + a8 * model_param.bk_model[8] +
                            a9 * model_param.bk_model[9] + a10 * model_param.bk_model[10] + a11 * model_param.bk_model[11] +
                            model_param.bk_model[12];
                    if (y > model_param.bk_model[13]) {
                        bin_ptr[j] = BOTTLE_PIXEL;  // 物料点
                        reg_ptr[j] = BOTTLE_PIXEL;

                    } else {
                        bin_ptr[j] = BK_PIXEL;  // 背景点
                    }
                }

                if (i % 2 == 0 || j % 2 == 0) {
                    continue;
                }
                else {
                    if (bin_ptr[j] == BOTTLE_PIXEL)  //如果是物料点，则把六通道的值合并
                    {
                        for (int k = 0; k < 3; k++) {
                            pix[k] = color_ptr1[3 * j + k];
                            //                        std::cout << "color_ptr1 pix[k]=" << pix[k] << " " << std::endl;
                        }
                        for (int k = 3; k < 6; k++) {
                            pix[k] = color_ptr2[3 * j + k - 3];
                            //                        std::cout << "color_ptr2 pix[k]=" << pix[k] << " " << std::endl;
                        }
                        for (int k = 6; k < 9; k++) {
                            pix[k] = color_ptr3[3 * j + k - 6];
                            //                        std::cout << "color_ptr2 pix[k]=" << pix[k] << " " << std::endl;
                        }
                        for (int k = 9; k < 12; k++) {
                            pix[k] = color_ptr4[3 * j + k - 9];
                            //                        std::cout << "color_ptr2 pix[k]=" << pix[k] << " " << std::endl;
                        }

                        reg_ptr[j] = PixPredict_LR(pix);
                    }
                }
            }
        }
    }

    //二次背景处理
    Mat element = getStructuringElement(MORPH_RECT, Size(3, 3));
    morphologyEx(bin_img, bin_img, MORPH_CLOSE, element);
    morphologyEx(bin_img, bin_img, MORPH_OPEN, element);
}


void Infra::ModelInfer_MLP(const cv::Mat &img1, const cv::Mat &img2, const cv::Mat &img3, const cv::Mat &img4,//识别结果图像
                           int start_pix, int end_pix,//起始和终止相元
                           cv::Mat &bin_img, //二值化图像
                           cv::Mat &reg_img, std::vector<DetectRes> &detect_boxes // 瓶身位置
) {
    cv::Mat ori_img1, ori_img2, ori_img3, ori_img4;
    ori_img1 = img1;
    ori_img2 = img2;
    ori_img3 = img3;
    ori_img4 = img4;

    int img_row = ori_img1.rows;
    int img_col = ori_img1.cols;
    bin_img = cv::Mat::zeros(img_row, img_col, CV_8UC1);
    reg_img = cv::Mat::zeros(img_row, img_col, CV_8UC1);
    unsigned short pix[12];
    for (DetectRes rect: detect_boxes) {  // 只预测检测框内的点。检测框外的点全部预测为0，即背景。
        int rect_x_top_left = start_pix;
        int rect_y_top_left = 1;
        int rect_x_bottom_right = end_pix - 1;
        int rect_y_bottom_right = ori_img1.rows;
        for (int i = rect_y_top_left; i < rect_y_bottom_right + 1; i++) {
            if (i == img_row) {
                break;
            }
            const unsigned char *color_ptr1 = ori_img1.ptr<unsigned char>(i);
            const unsigned char *color_ptr2 = ori_img2.ptr<unsigned char>(i);
            const unsigned char *color_ptr3 = ori_img3.ptr<unsigned char>(i);
            const unsigned char *color_ptr4 = ori_img4.ptr<unsigned char>(i);

            uchar *reg_ptr = reg_img.ptr<uchar>(i);
            uchar *bin_ptr = bin_img.ptr<uchar>(i);
            for (int j = rect_x_top_left; j < rect_x_bottom_right + 1; j++) {
                if (j == img_col) {
                    break;
                }

                if (bin_ptr[j] == UNKNOWN_PIXEL) {
                    unsigned short pix_new[12];
                    pix_new[0] = color_ptr1[3 * j + 0];
                    pix_new[1] = color_ptr1[3 * j + 1];
                    pix_new[2] = color_ptr1[3 * j + 2];
                    pix_new[3] = color_ptr2[3 * j + 0];
                    pix_new[4] = color_ptr2[3 * j + 1];
                    pix_new[5] = color_ptr2[3 * j + 2];
                    pix_new[6] = color_ptr3[3 * j + 0];
                    pix_new[7] = color_ptr3[3 * j + 1];
                    pix_new[8] = color_ptr3[3 * j + 2];
                    pix_new[9] = color_ptr4[3 * j + 0];
                    pix_new[10] = color_ptr4[3 * j + 1];
                    pix_new[11] = color_ptr4[3 * j + 2];

                    // 使用了12个通道作为输入
                    double hiden_out[MAX_HIDEN_NODE_NUM_BK] = {0};
                    for(int i = 0; i < HIDEN_NODE_NUM_BK; i++) {
                        for(int j = 0; j < 12; j++) {
                            hiden_out[i] += pix_new[j]*model_param.bk_model_layer1[i][j];
                        }
                        hiden_out[i] += model_param.bk_model_layer1[i][12];
                        hiden_out[i] = hiden_out[i] > 0 ? hiden_out[i] : 0;
                    }

                    double out[100] = {0};
                    int pix_class = 0;
                    for(int i = 0; i < 2; i++) {
                        for(int j = 0; j < HIDEN_NODE_NUM_BK; j++) {
                            out[i] += hiden_out[j]*model_param.bk_model_layer2[i][j];
                        }
                        out[i] += model_param.bk_model_layer2[i][HIDEN_NODE_NUM_BK];
                        if(out[i] >= out[pix_class]){
                            pix_class = i;
                        }
                    }

                    if (pix_class == 1) {
                        bin_ptr[j] = BOTTLE_PIXEL;  // 物料点
                        reg_ptr[j] = BOTTLE_PIXEL;
                    } else {
                        bin_ptr[j] = BK_PIXEL;  // 背景点
                    }
                }

                if (i % 2 == 0 || j % 2 == 0) {
                    continue;
                }
                else {
                    if (bin_ptr[j] == BOTTLE_PIXEL)  //如果是物料点，则把六通道的值合并
                    {
                        for (int k = 0; k < 3; k++) {
                            pix[k] = color_ptr1[3 * j + k];
                            //                        std::cout << "color_ptr1 pix[k]=" << pix[k] << " " << std::endl;
                        }
                        for (int k = 3; k < 6; k++) {
                            pix[k] = color_ptr2[3 * j + k - 3];
                            //                        std::cout << "color_ptr2 pix[k]=" << pix[k] << " " << std::endl;
                        }
                        for (int k = 6; k < 9; k++) {
                            pix[k] = color_ptr3[3 * j + k - 6];
                            //                        std::cout << "color_ptr2 pix[k]=" << pix[k] << " " << std::endl;
                        }
                        for (int k = 9; k < 12; k++) {
                            pix[k] = color_ptr4[3 * j + k - 9];
                            //                        std::cout << "color_ptr2 pix[k]=" << pix[k] << " " << std::endl;
                        }
                        reg_ptr[j] = PixPredict_MLP(pix);
                    }
                }
            }
        }
    }

    //二次背景处理
    Mat element = getStructuringElement(MORPH_RECT, Size(3, 3));
    morphologyEx(bin_img, bin_img, MORPH_CLOSE, element);
    morphologyEx(bin_img, bin_img, MORPH_OPEN, element);
}

void Infra::ModelInfer_LR_MLP(const cv::Mat &img1, const cv::Mat &img2, const cv::Mat &img3, const cv::Mat &img4,//识别结果图像
                           int start_pix, int end_pix,//起始和终止相元
                           cv::Mat &bin_img, //二值化图像
                           cv::Mat &reg_img, std::vector<DetectRes> &detect_boxes // 瓶身位置
) {
    cv::Mat ori_img1, ori_img2, ori_img3, ori_img4;
    ori_img1 = img1;
    ori_img2 = img2;
    ori_img3 = img3;
    ori_img4 = img4;

    int img_row = ori_img1.rows;
    int img_col = ori_img1.cols;
    bin_img = cv::Mat::zeros(img_row, img_col, CV_8UC1);
    reg_img = cv::Mat::zeros(img_row, img_col, CV_8UC1);
    unsigned short pix[12];
    for (DetectRes rect: detect_boxes) {  // 只预测检测框内的点。检测框外的点全部预测为0，即背景。
        int rect_x_top_left = start_pix;
        int rect_y_top_left = 0;
        int rect_x_bottom_right = end_pix - 1;
        int rect_y_bottom_right = ori_img1.rows;

        for (int i = rect_y_top_left; i < rect_y_bottom_right; i++) {
//            if (i == img_row) {
//                break;
//            }
            const unsigned char *color_ptr1 = ori_img1.ptr<unsigned char>(i);
            const unsigned char *color_ptr2 = ori_img2.ptr<unsigned char>(i);
            const unsigned char *color_ptr3 = ori_img3.ptr<unsigned char>(i);
            const unsigned char *color_ptr4 = ori_img4.ptr<unsigned char>(i);

            uchar *reg_ptr = reg_img.ptr<uchar>(i);
            uchar *bin_ptr = bin_img.ptr<uchar>(i);
            for (int j = rect_x_top_left; j < rect_x_bottom_right + 1; j++) {
                if (j == img_col) {
                    break;
                }

                if (bin_ptr[j] == UNKNOWN_PIXEL) {
                    unsigned short a0 = color_ptr1[3 * j];
                    unsigned short a1 = color_ptr1[3 * j + 1];
                    unsigned short a2 = color_ptr1[3 * j + 2];
                    unsigned short a3 = color_ptr2[3 * j];
                    unsigned short a4 = color_ptr2[3 * j + 1];
                    unsigned short a5 = color_ptr2[3 * j + 2];
                    unsigned short a6 = color_ptr3[3 * j];
                    unsigned short a7 = color_ptr3[3 * j + 1];
                    unsigned short a8 = color_ptr3[3 * j + 2];
                    unsigned short a9 = color_ptr4[3 * j];
                    unsigned short a10 = color_ptr4[3 * j + 1];
                    unsigned short a11 = color_ptr4[3 * j + 2];
                    float y =
                            a0 * model_param.bk_model[0] + a1 * model_param.bk_model[1] + a2 * model_param.bk_model[2] +
                            a3 * model_param.bk_model[3] + a4 * model_param.bk_model[4] + a5 * model_param.bk_model[5] +
                            a6 * model_param.bk_model[6] + a7 * model_param.bk_model[7] + a8 * model_param.bk_model[8] +
                            a9 * model_param.bk_model[9] + a10 * model_param.bk_model[10] + a11 * model_param.bk_model[11] +
                            model_param.bk_model[12];
                    if (y > model_param.bk_model[13]) {
                        bin_ptr[j] = BOTTLE_PIXEL;  // 物料点
                        reg_ptr[j] = BOTTLE_PIXEL;
                    } else {
                        bin_ptr[j] = BK_PIXEL;  // 背景点
                    }
                }

                if (i % 2 == 0 || j % 2 == 0) {
                    continue;
                }
                else {
                    if (bin_ptr[j] == BOTTLE_PIXEL)  //如果是物料点，则把六通道的值合并
                    {
                        for (int k = 0; k < 3; k++) {
                            pix[k] = color_ptr1[3 * j + k];
                            //                        std::cout << "color_ptr1 pix[k]=" << pix[k] << " " << std::endl;
                        }
                        for (int k = 3; k < 6; k++) {
                            pix[k] = color_ptr2[3 * j + k - 3];
                            //                        std::cout << "color_ptr2 pix[k]=" << pix[k] << " " << std::endl;
                        }
                        for (int k = 6; k < 9; k++) {
                            pix[k] = color_ptr3[3 * j + k - 6];
                            //                        std::cout << "color_ptr2 pix[k]=" << pix[k] << " " << std::endl;
                        }
                        for (int k = 9; k < 12; k++) {
                            pix[k] = color_ptr4[3 * j + k - 9];
                            //                        std::cout << "color_ptr2 pix[k]=" << pix[k] << " " << std::endl;
                        }

                        reg_ptr[j] = PixPredict_MLP(pix);
                    }
                }
            }
        }
    }

    //二次背景处理
    Mat element = getStructuringElement(MORPH_RECT, Size(3, 3));
    morphologyEx(bin_img, bin_img, MORPH_CLOSE, element);
    morphologyEx(bin_img, bin_img, MORPH_OPEN, element);
}


//模型单像素预测
uchar Infra::PixPredict_LR(unsigned short pix[]) {
    double pix_new[12];  // 当前lr使用了12个通道作为输入

    vector<int> class_max(CLASS_NUM);
    for (int i = 0; i < MODEL_NUM; i++) {
        for (int k = 0; k < CHANNEL_NUM_GGP; k++) {
            pix_new[k] = pix[k];
        }
        int class_a = model_param.model[i][0] - 1;
        int class_b = model_param.model[i][1] - 1;
        double sum = 0;
        //乘权重
        for (int j = 0; j < CHANNEL_NUM_GGP; j++) {
            sum = sum + pix_new[j] * model_param.model[i][j + 2];
        }
        //加偏置
        sum = sum + model_param.model[i][14];
        //判断分析
        if (sum < 0)
            class_max[class_a] = class_max[class_a] + 1;
        else
            class_max[class_b] = class_max[class_b] + 1;
    }
    int max_vote_class_idx = 0;  //最大投票对应的类别索引，值域为[0,CLASS_NUM-1]
    int pix_class = 0;
    int max_vote = 0;
    for (int i = 0; i < CLASS_NUM; i++) {
        if (class_max[i] > max_vote) {
            max_vote = class_max[i];
            max_vote_class_idx = i;
        }
    }
    // 灵敏度判别
    float score = float(max_vote) / (CLASS_NUM - 1); //最多可以获得(CLASS_NUM - 1)票，score范围是[0,1)
    if (score > (1 - lingmindu[max_vote_class_idx])) {
        pix_class = class_label[max_vote_class_idx];
    } else {
        pix_class = 0;
    }
#if PRINT_LOG
//        std::cout << "pix_class=" << pix_class << " " << std::endl;
#endif
    return pix_class;
}


//模型单像素预测
uchar Infra::PixPredict_MLP(unsigned short pix[]) {
    double pix_new[12];  // 当前lr使用了12个通道作为输入
    double hiden_out[HIDEN_NODE_NUM] = {0};
    for(int i = 0; i < HIDEN_NODE_NUM; i++) {
        for (int k = 0; k < CHANNEL_NUM_GGP; k++) {
            pix_new[k] = pix[k];
        }
        for(int j = 0; j < 12; j++) {
            hiden_out[i] += pix_new[j]*model_param.model_layer1[i][j];
        }
        hiden_out[i] += model_param.model_layer1[i][12];
//        std::cout << i << " :" << model_param.model_layer1[i][12] << " ";
        hiden_out[i] = hiden_out[i] > 0 ? hiden_out[i] : 0;
    }
//    std::cout << std::endl;

    double out[100] = {0};
    int pix_class = 0;
    for(int i = 0; i < CLASS_NUM; i++) {
        for(int j = 0; j < HIDEN_NODE_NUM; j++) {
            out[i] += hiden_out[j]*model_param.model_layer2[i][j];
        }
        out[i] += model_param.model_layer2[i][HIDEN_NODE_NUM];
        if(out[i] >= out[pix_class]){
            pix_class = i;
        }
    }
//    if(out[pix_class] < 1 - lingmindu[pix_class]){
//        pix_class = -1;
//    }
    pix_class += 1;
#if PRINT_LOG
    //    std::cout << "pix_class=" << pix_class << " " << std::endl;
#endif
    return pix_class;
}


//模型单像素预测
uchar Infra::PixPredict_ZW(unsigned short pix[]) {
    double pix_new[6];  // 当前lr使用了6个通道作为输入

    vector<int> class_max(CLASS_NUM);
    for (int i = 0; i < MODEL_NUM; i++) {
        for (int k = 0; k < CHANNEL_NUM_ZW; k++) {
            pix_new[k] = pix[k];
        }
        int class_a = model_param.model[i][0] - 1;
        int class_b = model_param.model[i][1] - 1;
        double sum = 0;
        //乘权重
        for (int j = 0; j < CHANNEL_NUM_ZW; j++) {
            sum = sum + pix_new[j] * model_param.model[i][j + 2];
        }
        //加偏置
        sum = sum + model_param.model[i][8];
        //判断分析
        if (sum < 0)
            class_max[class_a] = class_max[class_a] + 1;
        else
            class_max[class_b] = class_max[class_b] + 1;
    }
    int max_vote_class_idx = 0;  //最大投票对应的类别索引，值域为[0,CLASS_NUM-1]
    int pix_class = 0;
    int max_vote = 0;
    for (int i = 0; i < CLASS_NUM; i++) {
        if (class_max[i] > max_vote) {
            max_vote = class_max[i];
            max_vote_class_idx = i;
        }
    }
    // 灵敏度判别
    float score = float(max_vote) / (CLASS_NUM - 1); //最多可以获得(CLASS_NUM - 1)票，score范围是[0,1)
    if (score > (1 - lingmindu[max_vote_class_idx])) {
        pix_class = class_label[max_vote_class_idx];
    } else {
        pix_class = 0;
    }
#if PRINT_LOG
    //    std::cout << "pix_class=" << pix_class << " " << std::endl;
#endif
    return pix_class;
}

//uchar Infra::PixPredict_Rice(unsigned short pix[]) {
//    double pix_new[6];
//    vector<double> class_scores(CLASS_NUM, 0.0); // 存储每个类别的得分

//    for (int i = 0; i < MODEL_NUM; i++) {
//        for (int k = 0; k < CHANNEL_NUM_ZW; k++) {
//            pix_new[k] = pix[k];
//        }

//        int class_a = model_param.model[i][0] - 1; // 类别a
//        int class_b = model_param.model[i][1] - 1; // 类别b

//        double sum = 0;
//        // 计算加权和
//        for (int j = 0; j < CHANNEL_NUM_ZW; j++) {
//            sum = sum + pix_new[j] * model_param.model[i][j + 2];
//        }
//        // 加偏置
//        sum = sum + model_param.model[i][8];

//        // 根据结果更新类别得分（这里使用sigmoid函数的输出作为概率）
//        if (sum < 0) {
//            class_scores[class_a] += 1.0; // 增加类别a的投票
//        } else {
//            class_scores[class_b] += 1.0; // 增加类别b的投票
//        }
//    }

//    // 使用softmax函数计算概率
//    vector<double> probabilities(CLASS_NUM);
//    double max_score = *max_element(class_scores.begin(), class_scores.end());
//    double sum_exp = 0.0;

//    for (int i = 0; i < CLASS_NUM; i++) {
//        // 使用数值稳定的softmax计算
//        probabilities[i] = exp(class_scores[i] - max_score);
//        sum_exp += probabilities[i];
//    }

//    // 归一化得到概率
//    for (int i = 0; i < CLASS_NUM; i++) {
//        probabilities[i] /= sum_exp;
//    }

//    // 返回概率数组（可以修改为返回最高概率类别）
//    // 如果需要输出概率，可以将probabilities数组返回或存储到全局变量中

//    // 原来的逻辑：根据阈值判断最终类别
//    int max_vote_class_idx = 0;
//    double max_vote = class_scores[0];

//    for (int i = 1; i < CLASS_NUM; i++) {
//        if (class_scores[i] > max_vote) {
//            max_vote = class_scores[i];
//            max_vote_class_idx = i;
//        }
//    }

//    // 输出概率信息
//#if PRINT_LOG
//    std::cout << "Class probabilities: ";
//    for (int i = 0; i < CLASS_NUM; i++) {
//        std::cout << "C" << i << ":" << probabilities[i] << " ";
//    }
//    std::cout << std::endl;
//#endif

//    return max_vote_class_idx; // 返回最高概率类别
//}

void Infra::RegPure(cv::Mat &reg_img, cv::Mat &out_img,int int_h, int int_w, const std::vector<float>& vector_pure_thr)
{
    int int_row = reg_img.rows, int_col = reg_img.cols;
    out_img = cv::Mat::zeros(int_row, int_col, CV_8UC1);
    //初始化
    int int_mid_w = 0;
    int int_mid_h = 0;
    int int_rem_h = 0;
    int int_rem_w = 0;

    uchar *uchar_reg_img_data_centor;
    uchar *uchar_reg_img_data;
    uchar *uchar_rst_img_data;

    int_mid_h = floor(int_h / 2.0);    //向下取整
    int_mid_w = floor(int_w / 2.0);
    int_rem_h = int_h % 2;    //取余数
    int_rem_w = int_w % 2;
    vector<int> vector_int_area(CLASS_NUM+1, 0);
    //    纯度
//    for (int int_i = int_mid_h; int_i < int_row - int_mid_h + 1 - int_rem_h; int_i++)
//    {
//        uchar_reg_img_data_centor =  reg_img.ptr<uchar>(int_i);
//        uchar_rst_img_data = out_img.ptr<uchar>(int_i);
//
//        for (int int_j = int_mid_w; int_j < int_col - int_mid_w + 1 - int_rem_w; int_j++)
//        {
//            if (uchar_reg_img_data_centor[int_j] != 0 && uchar_reg_img_data_centor[int_j] != 255)
//            {
//                vector_int_area.clear();
//                vector_int_area.resize(CLASS_NUM+1, 0);
//                for (int int_a = int_i - int_mid_h; int_a < int_i + int_mid_h + int_rem_h; int_a++)
//                {
//                    uchar_reg_img_data = reg_img.ptr<uchar>(int_a);
//                    for (int int_b = int_j - int_mid_w; int_b < int_j + int_mid_w + int_rem_w; int_b++)
//                    {
//                        if (uchar_reg_img_data[int_b] != 0 && uchar_reg_img_data[int_b] != 255)
//                        {
//                            vector_int_area[uchar_reg_img_data[int_b]] += 1;
//                        }
//                    }
//                }
//                //判断阈值
//                int area = 0;
//                int rst = 255;
//                for(int cls = 1; cls < CLASS_NUM+1; cls ++){
//                    if (vector_int_area[cls] >= vector_pure_thr[cls] * int_h * int_w / 4 && vector_int_area[cls] >= area)
//                    {
//                        area = vector_int_area[cls];
//                        rst = cls;
//                    }

//                }
//                uchar_rst_img_data[int_j] = rst;
//            }
//            else if (uchar_reg_img_data_centor[int_j] == 255){
//                uchar_rst_img_data[int_j] = 255;
//            }
//        }
//    }

    for (int int_i = 0; int_i < int_row; int_i++)
    {
        uchar_reg_img_data_centor =  reg_img.ptr<uchar>(int_i);
        uchar_rst_img_data = out_img.ptr<uchar>(int_i);

        for (int int_j = 0; int_j < int_col; int_j++)
        {
            if (uchar_reg_img_data_centor[int_j] != 0 && uchar_reg_img_data_centor[int_j] != 255)
            {
                vector_int_area.clear();
                vector_int_area.resize(CLASS_NUM+1, 0);
                int all_pixel_num = 0;
                for (int int_a = int_i - int_mid_h; int_a < int_i + int_mid_h + int_rem_h; int_a++)
                {
                    if(int_a < 0 || int_a >= int_row){
                        continue;
                    }
                    uchar_reg_img_data = reg_img.ptr<uchar>(int_a);
                    for (int int_b = int_j - int_mid_w; int_b < int_j + int_mid_w + int_rem_w; int_b++)
                    {
                        if(int_b < 0 || int_b >= int_col){
                            continue;
                        }
                        if (uchar_reg_img_data[int_b] != 0 && uchar_reg_img_data[int_b] != 255)
                        {
                            vector_int_area[uchar_reg_img_data[int_b]] += 1;
                            all_pixel_num += 1;
                        }
                    }
                }
                //判断阈值
                int area = 0;
                int rst = 255;
                for(int cls = 1; cls < CLASS_NUM+1; cls ++){
                    if (vector_int_area[cls] * 1.0 / all_pixel_num >= vector_pure_thr[cls] && vector_int_area[cls] >= area)
                    {
                        area = vector_int_area[cls];
                        rst = cls;
                    }
                }
                uchar_rst_img_data[int_j] = rst;
            }
            else if (uchar_reg_img_data_centor[int_j] == 255){
                uchar_rst_img_data[int_j] = 255;
            }
        }
    }
}

std::vector<int> Infra:: PostProcessForRice(const cv::Mat &ori_img1,//原图
                                     cv::Mat &reg_img, //识别结果图像
                                     const cv::Mat &bin_img, //二值化图像
                                     cv::Mat &output_img,  //经过后处理的图像
                                     int *outputarea) {
    std::vector<int> hyper_classes;
    int img_row = reg_img.rows;
    int img_col = reg_img.cols;
    output_img = Mat::zeros(img_row, img_col, CV_8UC1);
    const uchar *bin_ptr;

    //分离通道
    Mat blue_img, green_img;
    vector<Mat> channels;
    split(ori_img1, channels);
    green_img = channels[1];
    blue_img = channels[2];
    float meanValue1 = 0.0;
    float meanValue2 = 0.0;
    float meanValue = 0.0;

    int sum_bottle_points = 0; // 物料点统计

    // 连通域分析
    Mat labels, stats, centroids;
    int numComponents = connectedComponentsWithStats(bin_img, labels, stats, centroids);

    for (int i = 1; i < numComponents; i++)
    {

        // 1. 判断连通域面积
        int narea = stats.at<int>(i, cv::CC_STAT_AREA);

        sum_bottle_points += narea;

        // 2. 获取当前连通域的掩码
        Mat mask = (labels == i);
        Mat connectedComponent = reg_img.mul(mask);

        // 统计每个连通域内个类别的像素分布情况
        vector<int> histogram(CLASS_NUM, 0);
        vector<int> second_histogram(CLASS_NUM, 0);
        for (int y = 0; y < connectedComponent.rows; y++)
        {
            for (int x = 0; x < connectedComponent.cols; x++)
            {
                if (connectedComponent.at<uchar>(y, x) > 0 and reg_img.at<uchar>(y, x) != 255)
                {
                    int val = reg_img.at<uchar>(y, x);
                    histogram[val - 1]++;
                }
            }
        }

        // 3. 统计该连通域内像素点最多的类别作为该连通域的类别
        int max_pixel_num = 0;
        int max_val = 0;
        int total_pixel_num = 0;
        for (int j = 0; j < CLASS_NUM; j++) {
            total_pixel_num += histogram[j];
            if (histogram[j] > max_pixel_num) {
                max_pixel_num = histogram[j];
                max_val = j;
            }
        }

        // 4. 将该连通域满足条件的像素都置为最多的类别
        for (int y = 0; y < mask.rows; y++)
        {
            uchar *output_img_ptr = output_img.ptr<uchar>(y);
            for (int x = 0; x < mask.cols; x++)
            {
                if (connectedComponent.at<uchar>(y, x)> 0)
                {
                    int val = reg_img.at<uchar>(y, x);
                    output_img_ptr[x] = val;
                    outputarea[output_img_ptr[x] - 1]++;
                }
            }
        }

    }
//        std::cout << "sum_bottle_points: " << sum_bottle_points << std::endl;

    return hyper_classes;
}

std::vector<int> Infra:: PostProcess(const cv::Mat &img1,//原图
                                     cv::Mat &reg_img, //识别结果图像
                                     const cv::Mat &bin_img, //二值化图像
                                     float(&fpet_thr)[30], //PET对应各类别参数
                                     int ndel_area, //删除的小连通域
                                     int nrlh_thr, //弱老化阈值 默认50 (0-350)
                                     int nyg_thr, //荧光阈值   默认170 （0-255）
                                     cv::Mat &output_img,  //经过后处理的图像
                                     std::vector<DetectRes> &detect_boxes,
                                     int *outputarea,
                                     int *outputnum) {
    std::vector<int> hyper_classes;
    int img_row = reg_img.rows;
    int img_col = reg_img.cols;
    output_img = Mat::zeros(img_row, img_col, CV_8UC1);
    const uchar *bin_ptr;

    cv::Mat ori_img1;
    if (_m3_model_type == enum_m3_model_type::ZIWAI) {
        ndel_area = 20;
        cv::resize(img1, ori_img1, cv::Size(img_col, img_row));
    }
    else{
        ori_img1 = img1;
        Mat mat_element1 = getStructuringElement(MORPH_RECT, Size(3, 3));
        morphologyEx(bin_img, bin_img, MORPH_ERODE, mat_element1);
    }
    //分离通道
    Mat blue_img, green_img;
    vector<Mat> channels;
    split(ori_img1, channels);
    green_img = channels[1];
    blue_img = channels[2];
    float meanValue1 = 0.0;
    float meanValue2 = 0.0;
    float meanValue = 0.0;

    for (DetectRes &rect : detect_boxes) {  // 只预测检测框内的点。检测框外的点全部预测为0，即背景。
        int sum_bottle_points = 0; // 物料点统计

        // 连通域分析
        Mat labels, stats, centroids;
        int numComponents = connectedComponentsWithStats(bin_img, labels, stats, centroids);

        for (int i = 1; i < numComponents; i++)
        {

            // 1. 判断连通域面积
            int narea = stats.at<int>(i, cv::CC_STAT_AREA);

            if (narea > ndel_area)
            {
                sum_bottle_points += narea;

                // 2. 获取当前连通域的掩码
                Mat mask = (labels == i);
                Mat connectedComponent = reg_img.mul(mask);

                if (_m3_model_type == enum_m3_model_type::ZIWAI){
                    //计算均值
                    Mat tmp_img1 = blue_img.mul(mask);
                    Mat tmp_img2 = green_img.mul(mask);
                    meanValue1 = mean(blue_img, tmp_img1)[0];
                    meanValue2 = mean(green_img, tmp_img2)[0];
                    meanValue = meanValue2 + meanValue1 / 2;
                }

                // 统计每个连通域内个类别的像素分布情况
                vector<int> histogram(CLASS_NUM, 0);
                vector<int> second_histogram(CLASS_NUM, 0);
                for (int y = 0; y < connectedComponent.rows; y++)
                {
                    for (int x = 0; x < connectedComponent.cols; x++)
                    {
                        if (connectedComponent.at<uchar>(y, x) > 0 and reg_img.at<uchar>(y, x) != 255)
                        {
                            int val = reg_img.at<uchar>(y, x);
                            histogram[val - 1]++;
                        }
                    }
                }

                // 3. 统计该连通域内像素点最多的类别作为该连通域的类别
                int max_pixel_num = 0;
                int max_val = 0;
                int total_pixel_num = 0;
                for (int j = 0; j < CLASS_NUM; j++) {
                    total_pixel_num += histogram[j];
                    if (histogram[j] > max_pixel_num) {
                        max_pixel_num = histogram[j];
                        max_val = j;
                    }
                }
                second_histogram = histogram;
                second_histogram[max_val] = 0;
                //找出第二多的类别
                int second_pixel_num = 0;
                int second_val = 0;
                for (int j = 0; j < CLASS_NUM; j++) {
                    if (second_histogram[j] > second_pixel_num) {
                        second_pixel_num = second_histogram[j];
                        second_val = j;
                    }
                }
//                std::cout << "max_val: " << max_val << std::endl;
//                std::cout << "second_val: " << second_val << std::endl;


                // 4. 将该连通域满足条件的像素都置为最多的类别
                if (_m3_model_type == enum_m3_model_type::ZIWAI) {
                    if (total_pixel_num > 0 && max_pixel_num > 0)
                    {
                        //荧光阈值判断，满足则置为荧光
                        if (max_val == 2 && meanValue1 > 255.0 - 1.0 * nyg_thr){
                            max_val = 1;
                        }
                        if (max_val == 1 && meanValue1 <= 255.0 - 1.0 * nyg_thr){
                            max_val = 2;
                        }
                        //判断弱老化是否为老化
                        if (max_val == 0 && meanValue < 1.0 * nrlh_thr){
                            max_val = 2;   //判定为正常
                        }

                        for (int y = 0; y < mask.rows; y++)
                        {
                            uchar *output_img_ptr = output_img.ptr<uchar>(y);
                            for (int x = 0; x < mask.cols; x++)
                            {
                                if (connectedComponent.at<uchar>(y, x)> 0)
                                {
                                    int val = reg_img.at<uchar>(y, x);
                                    output_img_ptr[x] = val;
                                    outputarea[output_img_ptr[x] - 1]++;
                                    if (val != max_val + 1)
                                    {
                                        outputarea[output_img_ptr[x] - 1]--;
                                        output_img_ptr[x] = max_val + 1;
                                        outputarea[output_img_ptr[x] - 1]++;

                                    }
                                }
                            }
                        }
                    }
                }
                else {

                    if (total_pixel_num > 0 && max_pixel_num > 0)
                    {
                        //pet与其他类别分阈值判断
                        if (max_val != 0 && second_val == 0)
                        {
                            float fpetrate = 1.0 * second_pixel_num / total_pixel_num;
                            if (fpetrate >= fpet_thr[max_val])
                            {
                                max_val = 0;
                            }
                        }

                        for (int y = 0; y < mask.rows; y++)
                        {
                            uchar *output_img_ptr = output_img.ptr<uchar>(y);
                            for (int x = 0; x < mask.cols; x++)
                            {
                                if (connectedComponent.at<uchar>(y, x) != 0)
                                {
                                    output_img_ptr[x] = (max_val + 1);
                                    outputarea[output_img_ptr[x] - 1]++;
                                }
                            }
                        }
                        //计数
                        outputnum[max_val]++;
                    }
                }

                // 5. 指定检测框类别，计算灵敏度
                rect.classes = max_val;
                /* 黄色瓶子在紫外下呈绿色，如果该类瓶子未加入训练，则像素点会被预测为背景。
                * 此时final_pixel_cls=0，sum_bottle_points=0。
                * 因此，我们专门处理了这种特殊情况，避免程序出错（max_pixel_num / (float) sum_bottle_points会为nan）。
                */
                if (sum_bottle_points == 0) {
                    rect.prob = 0.01;
                    if (_m3_model_type == enum_m3_model_type::ZIWAI) {
                        rect.classes = enum_ziwai_class_type::ZIWAI_YG;
                    }
                }
                else {
                    rect.prob = max_pixel_num / (float)sum_bottle_points;
                }
                hyper_classes.push_back(rect.classes);
            }
            else if(narea > 20){
                sum_bottle_points += narea;

                // 2. 获取当前连通域的掩码
                Mat mask = (labels == i);
                Mat connectedComponent = reg_img.mul(mask);

                if (_m3_model_type == enum_m3_model_type::ZIWAI){
                    //计算均值
                    Mat tmp_img1 = blue_img.mul(mask);
                    Mat tmp_img2 = green_img.mul(mask);
                    meanValue1 = mean(blue_img, tmp_img1)[0];
                    meanValue2 = mean(green_img, tmp_img2)[0];
                    meanValue = meanValue2 + meanValue1 / 2;
                }

                // 统计每个连通域内个类别的像素分布情况
                vector<int> histogram(CLASS_NUM, 0);
                vector<int> second_histogram(CLASS_NUM, 0);
                for (int y = 0; y < connectedComponent.rows; y++)
                {
                    const unsigned char *color_ptr1 = ori_img1.ptr<unsigned char>(y);
                    for (int x = 0; x < connectedComponent.cols; x++)
                    {
                        if (connectedComponent.at<uchar>(y, x) != 0 and reg_img.at<uchar>(y, x) != 255)
                        {
                            int val = reg_img.at<uchar>(y, x);
                            histogram[val - 1]++;
                        }
                    }
                }

                // 3. 统计该连通域内像素点最多的类别作为该连通域的类别
                int max_pixel_num = 0;
                int max_val = 0;
                int total_pixel_num = 0;
                for (int j = 0; j < CLASS_NUM; j++) {
                    total_pixel_num += histogram[j];
                    if (histogram[j] > max_pixel_num) {
                        max_pixel_num = histogram[j];
                        max_val = j;
                    }
                }
                second_histogram = histogram;
                second_histogram[max_val] = 0;
                //找出第二多的类别
                int second_pixel_num = 0;
                int second_val = 0;
                for (int j = 0; j < CLASS_NUM; j++) {
                    if (second_histogram[j] > second_pixel_num) {
                        second_pixel_num = second_histogram[j];
                        second_val = j;
                    }
                }

                // 4. 将该连通域满足条件的像素都置为最多的类别
                if (_m3_model_type == enum_m3_model_type::ZIWAI) {
                    if (total_pixel_num > 0 && max_pixel_num > 0)
                    {
                        //荧光阈值判断，满足则置为荧光
                        if (max_val == 2 && meanValue1 > 255.0 - 1.0 * nyg_thr){
                            max_val = 1;
                        }
                        if (max_val == 1 && meanValue1 <= 255.0 - 1.0 * nyg_thr){
                            max_val = 2;
                        }
                        //判断是否为弱老化
                        if (max_val == 0 && meanValue < 1.0 * nrlh_thr){
                            max_val = 2;
                        }

                        for (int y = 0; y < mask.rows; y++)
                        {
                            uchar *output_img_ptr = output_img.ptr<uchar>(y);
                            for (int x = 0; x < mask.cols; x++)
                            {
                                if (connectedComponent.at<uchar>(y, x)> 0)
                                {
//                                    int val = reg_img.at<uchar>(y, x);
//                                    output_img_ptr[x] = val;
//                                    outputarea[output_img_ptr[x] - 1]++;
//                                    if (val != max_val + 1)
//                                    {
//                                        outputarea[output_img_ptr[x] - 1]--;
//                                        output_img_ptr[x] = max_val + 1;
//                                        outputarea[output_img_ptr[x] - 1]++;
//
//                                    }
                                    output_img_ptr[x] = max_val + 1;
                                    outputarea[output_img_ptr[x] - 1]++;
                                }
                            }
                        }
                    }
                }
                else {
                    if (total_pixel_num > 0 && max_pixel_num > 0)
                    {
                        float fmaxrate = 1.0 * max_pixel_num / total_pixel_num;
                        float fpetrate = 1.0 * histogram[0] / total_pixel_num;

                        if (max_val != 0 && second_val == 0){
                            if (fpetrate >= fpet_thr[max_val])
                            {
                                max_val = 0;    //置为PET
                            }
                        }

                        if(narea < 100 && fpetrate > 0.1 && (fmaxrate < 0.5 || max_pixel_num < 7)){
                            max_val = 0;//置为PET
                            for (int y = 0; y < mask.rows; y++)
                            {
                                uchar *output_img_ptr = output_img.ptr<uchar>(y);
                                for (int x = 0; x < mask.cols; x++)
                                {
                                    if (connectedComponent.at<uchar>(y, x) != 0)
                                    {

                                        output_img_ptr[x] = (max_val + 1);
                                        outputarea[output_img_ptr[x] - 1]++;
                                    }
                                }
                            }
                            //计数
                            outputnum[max_val]++;
                        }
                        else if (total_pixel_num < 10 && fpetrate < 0.1)
                        {
                            //所有像素置为背景
                            for (int y = 0; y < mask.rows; y++)
                            {
                                uchar *output_img_ptr = output_img.ptr<uchar>(y);
                                for (int x = 0; x < mask.cols; x++)
                                {
                                    if (connectedComponent.at<uchar>(y, x) != 0)
                                    {
                                        int val = reg_img.at<uchar>(y, x);
                                        if (val != 0)
                                        {
                                            output_img_ptr[x] = 0;
                                        }
                                    }
                                }
                            }
                        }
                        else
                        {
                            //保留本身硅胶、PC和PVC的像素，剩余的像素置为PET
                            for (int y = 0; y < mask.rows; y++)
                            {
                                uchar *output_img_ptr = output_img.ptr<uchar>(y);
                                for (int x = 0; x < mask.cols; x++)
                                {
                                    int tmp_val = 255;
                                    if (connectedComponent.at<uchar>(y, x) != 0)
                                    {
//                                        int val = reg_img.at<uchar>(y, x);
//                                        output_img_ptr[x] = val;
//                                        outputarea[output_img_ptr[x] - 1]++;
//                                        if (val != max_val + 1)
//                                        {
//                                            outputarea[output_img_ptr[x] - 1]--;
//                                            output_img_ptr[x] = 0 + 1;
//                                            outputarea[output_img_ptr[x] - 1]++;
//
//                                        }
                                        int val = reg_img.at<uchar>(y, x);
                                        if (val == 255 && tmp_val == 255){
                                            continue;
                                        }
                                        if(val == 255){
                                            output_img_ptr[x] = tmp_val;
                                        } else if (val != max_val + 1) {
                                            output_img_ptr[x] = 0 + 1;
                                        } else{
                                            output_img_ptr[x] = val;
                                        }
                                        outputarea[output_img_ptr[x] - 1]++;
                                        tmp_val = output_img_ptr[x];
                                    }
                                }
                            }
                            //计数
                            outputnum[max_val]++;
                        }

                    }
                }

                // 5. 指定检测框类别，计算灵敏度
                rect.classes = max_val;
                /* 黄色瓶子在紫外下呈绿色，如果该类瓶子未加入训练，则像素点会被预测为背景。
                * 此时final_pixel_cls=0，sum_bottle_points=0。
                * 因此，我们专门处理了这种特殊情况，避免程序出错（max_pixel_num / (float) sum_bottle_points会为nan）。
                */
                if (sum_bottle_points == 0) {
                    rect.prob = 0.01;
                    if (_m3_model_type == enum_m3_model_type::ZIWAI) {
                        rect.classes = enum_ziwai_class_type::ZIWAI_YG;
                    }
                }
                else {
                    rect.prob = max_pixel_num / (float)sum_bottle_points;
                }
                hyper_classes.push_back(rect.classes);
            }

        }
//        std::cout << "sum_bottle_points: " << sum_bottle_points << std::endl;
    }

    return hyper_classes;
}

void Infra::shift_class_id(std::vector<DetectRes> &detect_boxes, std::vector<int> hyper_classes, int n_dl_classes) {
    /*
    * 深度学习模型输出的标签id为0,1,2,3，材质识别模型输出的标签为1,2,3
    * 该函数将材质识别模型输出的标签修改为4,5,6，从而与深度学习模型保持统一，方便上位机开放标签定义的接口
    */
    for (size_t i = 0; i < detect_boxes.size(); ++i) {
        detect_boxes[i].classes = hyper_classes[i] + n_dl_classes - 1;
    }
}

void Infra::update_probs(std::vector<DetectRes> &new_boxes, std::vector<DetectRes> old_boxes) {
    /*
     * 将高光谱区域old_boxes的灵敏度赋给可见区域的new_boxes
     */
    for (size_t i = 0; i < new_boxes.size(); ++i) {
        new_boxes[i].prob = old_boxes[i].prob;
    }
}

//void Infra::readJson(const char* config_path){
//    std::string config_path_str(config_path);
//    if(config_path_str.rfind(".json") != std::string::npos){

//        if (readjsondata.fileExists(config_path_str)){
//            // 解析JSON文件
//            jsonData_buffer = new uint8_t[MAX_MODEL_FILE_SIZE];
//            memset(jsonData_buffer, 0, MAX_MODEL_FILE_SIZE);

//            int dlc_len = read_encrypted_file(config_path_str.c_str(), (char*)(&jsonData_buffer[0]), MAX_MODEL_FILE_SIZE);
//            if (dlc_len <= 0) {
//                printf("Open json file failed: %s\n", config_path_str.c_str());
//                return;
//            }
//            std::string config_path_tmp = "config_tmp.json";
//            saveBufferToFile(jsonData_buffer, dlc_len, config_path_tmp);

//            try{
//                jsonData = readjsondata.parseJsonFromFile(config_path_tmp);
//            }
//            catch (...) {
//                std::cerr << "ERROR: ************ json 文件读取失败！***********." << std::endl;
//                return;
//            }

//            if (remove(config_path_tmp.c_str())==0){
//                std::cout<< "config_tmp.json 文件删除成功！" << std::endl;
//            }else{perror("config_tmp.json 文件删除失败");}

//            if (jsonData.contains("ai")){
//                const json& aiObj = jsonData["ai"];
//                for (json::const_iterator it = aiObj.begin(); it != aiObj.end(); ++it){
//                    try{
//                        readjsondata.getJsonValue(it.key(),it.value(),m_mapConfig);
//                    }
//                    catch (...) {
//                        std::cerr << "ERROR: ************  ***********." << std::endl;
//                        std::cerr <<" json解析类型错误 : key: "<<it.key()<<" , value: "<<it.value()<< std::endl;
//                        std::cerr << "ERROR: ************  ***********." << std::endl;
//                    }            }
//            }
//        }
//    }
//}

//std::string Infra::getConfigJsonData(std::string& key){
//    // 提取特定键的值
//    std::string value = readjsondata.getValueFromJsonByKey(jsonData, key);
//    return value;
//}

#endif
