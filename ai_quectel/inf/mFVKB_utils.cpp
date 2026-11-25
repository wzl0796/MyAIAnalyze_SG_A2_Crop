#define Q_OS_UNIX

#ifdef Q_OS_UNIX

#include "mFVKB_utils.h"
#include <sys/stat.h>
#include <dirent.h>

cv::Mat GetImgData(char* p)
{
    cv::Mat out_img = cv::Mat::zeros(20, 1024, CV_8UC3);
    int a = 12;
    for (int i = 0; i < 20; i++)
    {
        uchar* out_ptr = out_img.ptr<uchar>(i);
        for (int j = 0; j < 1024; j++)
        {
            out_ptr[3 * j] = p[a++];
            out_ptr[3 * j + 1] = p[a++];
            out_ptr[3 * j + 2] = p[a++];
        }
    }
    return out_img;
}


void GetEjData(cv::Mat inject_img, char EjData[], char* p)
{
    unsigned char Data[161] = { 0 };
    int img_row = inject_img.rows, img_col = inject_img.cols;
    for (int i = 0; i < img_row; i++)
    {
        uchar* out_ptr = inject_img.ptr<uchar>(i);
        for (int j = 0; j < img_col; j++)
        {
            if (out_ptr[j] > 1)
                Data[i * 8 + 8 - 1 - j / 8] += 1 << (j % 8);
        }
    }
    EjData[0] = 0xAA;
    EjData[1] = 0xAA;
    EjData[2] = 0xAA;
    EjData[3] = 0xAA;
    EjData[4] = p[4];
    EjData[5] = p[5];
    EjData[6] = p[6];
    EjData[10] = 0x00;
    EjData[11] = 0xA0;
    for (int i = 0; i < 160; i++)
    {
        EjData[i + 12] = Data[i];
    }
    EjData[172] = 0x00;
    EjData[173] = 0x00;
    EjData[174] = 0x55;
    EjData[175] = 0x55;
    EjData[176] = 0x55;
    EjData[177] = 0x55;
}

int GetImgRow(char* p)
{
    unsigned char b[8];
    int row_num = 0;
    int a = 0;
    for (int i = 0; i < 8; i++)
    {
        b[i] = p[i];
    }
    row_num = b[4] * 256 * 256 + b[5] * 256 + b[6];
    return row_num;
}

void GetBigImg(const cv::Mat& line_img, cv::Mat big_img)
{
    cv::vconcat(big_img(cv::Rect(0, 20, big_img.cols, big_img.rows - 20)), line_img, big_img);
}

cv::Mat ReadImg(const char* pic_path)
{
    cv::Mat img = cv::imread(pic_path, cv::IMREAD_UNCHANGED);
    if (!img.data)
    {
        std::cout << "¶ÁÈ¡Í¼ÏñÊ§°Ü" << std::endl;
        return img;
    }
    else
        return img;
}

std::vector<std::string> Split(const std::string& s, char delim)
{
    std::vector<std::string> v;
    std::stringstream strstream(s);
    std::string tmp;
    while (getline(strstream, tmp, delim))
    {
        v.push_back(tmp);
    }
    return v;
}

//std::vector<std::string> GetFileNames(const std::string& file_path)
//{
//    std::vector<std::string> file_names;
//    cv::glob(file_path, file_names);
//    return file_names;
//}

int SvmTest(unsigned char pix[], char class_num, int model_svm[][12], char class_label[])
{
    int class_max[5] = { 0 };
    int test_pix[10] = { 0 };
    test_pix[0] = pix[0];
    test_pix[1] = pix[1];
    test_pix[2] = pix[2];
    test_pix[3] = pix[0] * pix[1];
    test_pix[4] = pix[0] * pix[2];
    test_pix[5] = pix[1] * pix[2];
    test_pix[6] = pix[0] * pix[0];
    test_pix[7] = pix[1] * pix[1];
    test_pix[8] = pix[2] * pix[2];
    test_pix[9] = 1;
    int model_num = class_num * (class_num - 1) / 2;

    for (int i = 0; i < model_num; i++)
    {
        int class_one = model_svm[i][0] - 1;
        int class_two = model_svm[i][1] - 1;
        double sum = 0;
        for (int j = 0; j < 10; j++)
        {
            sum = sum + test_pix[j] * model_svm[i][j + 2];
        }
        if (sum > 0)
            class_max[class_one] = class_max[class_one] + 1;
        else
            class_max[class_two] = class_max[class_two] + 1;
    }

    int max_idx = 0;
    int pix_class = 0;
    int max_status = 0;
    for (int i = 0; i < class_num; i++)
    {
        if (class_max[i] > max_status)
        {
            max_status = class_max[i];
            max_idx = i;
        }
    }
    pix_class = class_label[max_idx];
    return pix_class;
}

int LdaTest(unsigned char pix[], char class_num, double model_lda[], char class_label[])
{
    int class_max[2] = { 0 };
    int test_pix[4] = { 0 };
    test_pix[1] = pix[0];
    test_pix[2] = pix[1];
    test_pix[3] = pix[2];
    test_pix[0] = 1;
    int model_num = class_num * (class_num - 1) / 2;

    for (int i = 0; i < model_num; i++)
    {
        int class_one = model_lda[0] - 1;
        int class_two = model_lda[1] - 1;
        double sum = 0;
        for (int j = 0; j < 9; j++)
        {
            sum = sum + test_pix[j] * model_lda[j + 2];
        }
        if (sum > 0)
            class_max[class_one] = class_max[class_one] + 1;
        else
            class_max[class_two] = class_max[class_two] + 1;
    }

    int max_idx = 0;
    int pix_class = 0;
    int max_status = 0;
    for (int i = 0; i < class_num; i++)
    {
        if (class_max[i] > max_status)
        {
            max_status = class_max[i];
            max_idx = i;
        }
    }
    pix_class = class_label[max_idx];
    return pix_class;
}

void MyInfection(const cv::Mat& reg_img,  //»µµãÍ¼Ïñ
    const cv::Mat& bin_img, //¶þÖµ»¯Í¼Ïñ
    cv::Mat& des_img, //´«È¾ºó½á¹û
    int num   //´«È¾È¦Êý
)
{
    des_img = reg_img.clone();
    for (int n = 0; n < num; n++)
    {
        cv::Mat element = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
        cv::dilate(des_img, des_img, element);
        des_img = des_img & bin_img;
    }
}
void MyRegPure(const cv::Mat& reg_img, //Ê¶±ð½á¹ûÍ¼Ïñ
    const cv::Mat& bin_img, //¶þÖµ»¯Í¼Ïñ
    cv::Mat& out_img, int front_mid_h_, int purity_thre_  //½á¹û
)
{
    int back_mid_h_ = front_mid_h_;
    int front_mid_w_ = front_mid_h_;
    int back_mid_w_ = front_mid_h_;
    out_img = cv::Mat::zeros(reg_img.rows, reg_img.cols, CV_8UC1);

    cv::Mat reg_img_expand;
    cv::copyMakeBorder(reg_img, reg_img_expand, front_mid_h_, back_mid_h_, front_mid_w_, back_mid_w_, cv::BORDER_REFLECT_101);

    //¼ÆËã»ý·ÖÍ¼
    cv::Mat integral_img;
    cv::integral(reg_img_expand, integral_img);

    //¼ÆËãÇøÓò´¿¶È
    for (int i = front_mid_h_ + 1; i < reg_img.rows + front_mid_h_ + 1; i++)
    {
        const int* top_inte_ptr = integral_img.ptr<int>(i - front_mid_h_ - 1);
        const int* bottom_inte_ptr = integral_img.ptr<int>(i + back_mid_h_);
        const uchar* bin_ptr = bin_img.ptr<uchar>(i - front_mid_h_ - 1);
        uchar* out_ptr = out_img.ptr<uchar>(i - front_mid_h_ - 1);
        for (int j = front_mid_w_ + 1; j < reg_img.cols + front_mid_w_ + 1; j++)
        {
            if (bin_ptr[j - front_mid_w_ - 1] == 255)
            {
                int sum_val = bottom_inte_ptr[j + back_mid_w_] - top_inte_ptr[j + back_mid_w_] - bottom_inte_ptr[j - front_mid_w_ - 1]
                    + top_inte_ptr[j - front_mid_w_ - 1];

                if (sum_val > 255 * purity_thre_)
                    out_ptr[j - front_mid_w_ - 1] = 255;
            }
        }
    }
}
void ColorSort(const cv::Mat& color_img, int step1, int step2, int sel_thre1, int sel_type, const cv::Mat& bin_img, cv::Mat& out_img)
{
    //É«²îËã·¨
    //step1, step2, :rgbÆäÖÐÁ½¸öÍ¨µÀ
    int img_row = color_img.rows, img_col = color_img.cols;
    out_img = cv::Mat::zeros(img_row, img_col, CV_8UC1);
    float sel_thre = static_cast<float>(sel_thre1) / 100.0;
    if (sel_type == 0)  //Ñ¡°µ
    {
        for (int i = 0; i < img_row; i++)
        {
            const uchar* color_ptr = color_img.ptr<uchar>(i);
            const uchar* bin_ptr = bin_img.ptr<uchar>(i);
            uchar* out_ptr = out_img.ptr<uchar>(i);
            for (int j = 0; j < img_col; j++)
            {
                if (bin_ptr[j] == 255)  //ÎªÇ°¾°
                {
                    float pixel_val1 = static_cast<float>(color_ptr[3 * j + step1]);
                    float pixel_val2 = static_cast<float>(color_ptr[3 * j + step2]);

                    if (pixel_val1 < (pixel_val1 + pixel_val2) * sel_thre)
                        out_ptr[j] = 255;
                }
            }
        }
    }
    else  //Ñ¡ÁÁ
    {
        for (int i = 0; i < img_row; i++)
        {
            const uchar* color_ptr = color_img.ptr<uchar>(i);
            const uchar* bin_ptr = bin_img.ptr<uchar>(i);
            uchar* out_ptr = out_img.ptr<uchar>(i);
            for (int j = 0; j < img_col; j++)
            {
                if (bin_ptr[j] == 255)  //ÎªÇ°¾°
                {
                    float pixel_val1 = static_cast<float>(color_ptr[3 * j + step1]);
                    float pixel_val2 = static_cast<float>(color_ptr[3 * j + step2]);

                    if (pixel_val1 > (pixel_val1 + pixel_val2) * sel_thre)
                        out_ptr[j] = 255;
                }
            }
        }
    }
}

void LabelColor(const cv::Mat& reg_img, cv::Mat& color_img)
{
    int img_row = reg_img.rows, img_col = reg_img.cols;
    color_img = cv::Mat::zeros(img_row, img_col, CV_8UC3);
    for (int i = 0; i < img_row; i++)
    {
        const uchar* reg_ptr = reg_img.ptr<uchar>(i);
        uchar* color_ptr = color_img.ptr<uchar>(i);
        for (int j = 0; j < img_col; j++)
        {
            if (reg_ptr[j] > 0)
            {
                // ºì£º255 0 0 ÂÌ£º0 255 0 À¶£º 0 0 255
                if (reg_ptr[j] == 1)
                {
                    color_ptr[3 * j] = 255;//ºì
                    color_ptr[3 * j + 1] = 0;
                    color_ptr[3 * j + 2] = 0;
                }
                else if (reg_ptr[j] == 2)
                {
                    color_ptr[3 * j] = 0;//ÂÌ
                    color_ptr[3 * j + 1] = 255;
                    color_ptr[3 * j + 2] = 0;
                }
                else if (reg_ptr[j] == 3)
                {
                    color_ptr[3 * j] = 0;//À¶
                    color_ptr[3 * j + 1] = 0;
                    color_ptr[3 * j + 2] = 255;
                }
                else if (reg_ptr[j] == 4)
                {
                    color_ptr[3 * j] = 0;
                    color_ptr[3 * j + 1] = 255;
                    color_ptr[3 * j + 2] = 255;
                }
                else if (reg_ptr[j] == 5)
                {
                    color_ptr[3 * j] = 255;
                    color_ptr[3 * j + 1] = 0;
                    color_ptr[3 * j + 2] = 255;
                }
                else if (reg_ptr[j] == 6)
                {
                    color_ptr[3 * j] = 255;
                    color_ptr[3 * j + 1] = 255;
                    color_ptr[3 * j + 2] = 0;
                }
                else if (reg_ptr[j] == 7)
                {
                    color_ptr[3 * j] = 0;
                    color_ptr[3 * j + 1] = 125;
                    color_ptr[3 * j + 2] = 125;
                }
                else if (reg_ptr[j] == 8)
                {
                    color_ptr[3 * j] = 125;
                    color_ptr[3 * j + 1] = 0;
                    color_ptr[3 * j + 2] = 125;
                }
                else if (reg_ptr[j] == 9)
                {
                    color_ptr[3 * j] = 125;
                    color_ptr[3 * j + 1] = 125;
                    color_ptr[3 * j + 2] = 0;
                }
                else if (reg_ptr[j] == 10)
                {
                    color_ptr[3 * j] = 125;
                    color_ptr[3 * j + 1] = 0;
                    color_ptr[3 * j + 2] = 0;
                }
                else if (reg_ptr[j] == 11)
                {
                    color_ptr[3 * j] = 0;
                    color_ptr[3 * j + 1] = 125;
                    color_ptr[3 * j + 2] = 0;
                }
                else if (reg_ptr[j] == 12)
                {
                    color_ptr[3 * j] = 0;
                    color_ptr[3 * j + 1] = 0;
                    color_ptr[3 * j + 2] = 125;
                }
                else if (reg_ptr[j] == 13)
                {
                    color_ptr[3 * j] = 125;
                    color_ptr[3 * j + 1] = 125;
                    color_ptr[3 * j + 2] = 125;
                }
                else if (reg_ptr[j] == 14)
                {
                    color_ptr[3 * j] = 200;
                    color_ptr[3 * j + 1] = 200;
                    color_ptr[3 * j + 2] = 200;
                }
                else if (reg_ptr[j] == 15)
                {
                    color_ptr[3 * j] = 255;
                    color_ptr[3 * j + 1] = 255;
                    color_ptr[3 * j + 2] = 255;
                }
            }
        }
    }
}


// windows
void getAllFiles(string path, vector<string>& filenames, string fileType)
{
    string p;
    DIR *p_dir = opendir(path.c_str());
    if (p_dir == nullptr) {
        return;
    }
    struct dirent *p_file = nullptr;
    while ((p_file = readdir(p_dir)) != nullptr) {
        if (strcmp(p_file->d_name, ".") != 0 &&
            strcmp(p_file->d_name, "..") != 0) {
            std::string cur_file_name(p_file->d_name);
            filenames.push_back(path + "/" + cur_file_name);
        }
    }
    closedir(p_dir);
}


// windows
void getAllFiles(string path, vector<string>& filenames1, vector<string>& filenames2, string fileType)
{
    string p;
    vector<string> filenames;
    DIR *p_dir = opendir(path.c_str());
    if (p_dir == nullptr) {
        return;
    }
    struct dirent *p_file = nullptr;
    while ((p_file = readdir(p_dir)) != nullptr) {
        if (strcmp(p_file->d_name, ".") != 0 &&
            strcmp(p_file->d_name, "..") != 0) {
            std::string cur_file_name(p_file->d_name);
            filenames.push_back(cur_file_name);
        }
    }
    closedir(p_dir);

    string s0 = "_0.";
    string s1 = "_1.";
    for (size_t i = 0; i < filenames.size(); i++) {
        string::size_type pos = 0;
        pos = filenames[i].find(s0);
        if (pos != string::npos) {
            filenames1.push_back(path + "/" + filenames[i]);
            filenames2.push_back(path + "/" + filenames[i].replace(pos, s0.size(), s1));
        }

    }
}

// windows
void getAllFiles(string path, vector<string>& filenames1, vector<string>& filenames2, vector<string>& filenames3, vector<string>& filenames4, string fileType)
{
    string p;
    vector<string> filenames;
    DIR *p_dir = opendir(path.c_str());
    if (p_dir == nullptr) {
        return;
    }
    struct dirent *p_file = nullptr;
    while ((p_file = readdir(p_dir)) != nullptr) {
        if (strcmp(p_file->d_name, ".") != 0 &&
            strcmp(p_file->d_name, "..") != 0) {
            std::string cur_file_name(p_file->d_name);
            filenames.push_back(cur_file_name);
        }
    }
    closedir(p_dir);

    string s0 = "_I0.";
    string s1 = "_I1.";
    string s2 = "_I2.";
    string s3 = "_I3.";
    for (size_t i = 0; i < filenames.size(); i++) {
        string::size_type pos = 0;
        pos = filenames[i].find(s0);
        if (pos != string::npos) {
            filenames1.push_back(path + "/" + filenames[i]);
            filenames2.push_back(path + "/" + filenames[i].replace(pos, s0.size(), s1));
            filenames3.push_back(path + "/" + filenames[i].replace(pos, s0.size(), s2));
            filenames4.push_back(path + "/" + filenames[i].replace(pos, s0.size(), s3));
        }

    }
}

// linux
/*
void getAllFiles(string path, vector<string>& filenames, string fileType)
{
    const char * c_path = path.data();
    DIR* pDir;
    struct dirent *ptr;
    struct stat s;
    lstat(c_path, &s);
    if(!S_ISDIR(s.st_mode)){
        std::cout<<"not a valid directory: " << c_path << std::endl;
        return;
    }
    if(!(pDir = opendir(c_path))){
        std::cout<<"opendir error: " << c_path << std::endl;
    }
    int i = 0;
    std::string subFile;
    while((ptr = readdir(pDir)) != 0){
        subFile = ptr->d_name;
        if(subFile == "." || subFile == "..")
            continue;
        subFile = path + subFile;
        std::cout << ++i<< ":" << subFile << std::endl;
        filenames.push_back(subFile);
    }
    closedir(pDir);
}
*/

// linux
/*
void getAllFiles(string path, vector<string>& filenames1, vector<string>& filenames2, string fileType)
{
    const char * c_path = path.data();
    DIR* pDir;
    vector<string> filenames;
    struct dirent *ptr;
    struct stat s;
    lstat(c_path, &s);
    if(!S_ISDIR(s.st_mode)){
        std::cout<<"not a valid directory: " << c_path << std::endl;
        return;
    }
    if(!(pDir = opendir(c_path))){
        std::cout<<"opendir error: " << c_path << std::endl;
    }
    int i = 0;
    std::string subFile;
    while((ptr = readdir(pDir)) != 0){
        subFile = ptr->d_name;
        if(subFile == "." || subFile == "..")
            continue;
        subFile = path + subFile;
        std::cout << ++i<< ":" << subFile << std::endl;
        filenames.push_back(subFile);
    }
    closedir(pDir);

    string s0 = "_0.";
    string s1 = "_1.";
    for (size_t i = 0; i < filenames.size(); i++) {
        string::size_type pos = 0;
        pos = filenames[i].find(s0);
        if (pos != string::npos) {
            filenames1.push_back(filenames[i]);
            filenames2.push_back(filenames[i].replace(pos, s0.size(), s1));
        }

    }
}
 */


int read_files_in_dir(const char* p_dir_name, std::vector<std::string>& file_names) {
    DIR* p_dir = opendir(p_dir_name);
    if (p_dir == nullptr) {
        return -1;
    }

    struct dirent* p_file = nullptr;
    while ((p_file = readdir(p_dir)) != nullptr) {
        if (strcmp(p_file->d_name, ".") != 0 &&
            strcmp(p_file->d_name, "..") != 0) {
            std::string cur_file_name(p_file->d_name);
            file_names.push_back(cur_file_name);
        }
    }

    closedir(p_dir);
    return 0;
}

int delete_dir(string path){
    DIR* p_dir = opendir(path.data());
    if (p_dir == nullptr) {
        return -1;
    }

    struct dirent* p_file = nullptr;
    while ((p_file = readdir(p_dir)) != nullptr) {
        if (strcmp(p_file->d_name, ".") != 0 &&
            strcmp(p_file->d_name, "..") != 0) {
            std::string subFile = path + p_file->d_name;
            std::remove(subFile.c_str());
        }
    }

    closedir(p_dir);

    std::remove(path.c_str());
    return 0;
}


unsigned char* meyer_decrypted(std::string lr_model){
    unsigned char p_onnx_key[6] = { 0xA2,0xB2,0x12,0x24,0x33,0x66 };
    FILE* fp = fopen(lr_model.c_str(), "rb");
    if (fp == nullptr) {
        std::cerr << "Failed to open " << lr_model << std::endl;
        return nullptr;
    }
    fseek(fp, 0, SEEK_END);
    int model_len = ftell(fp);
    unsigned char* model = (unsigned char*)malloc(model_len);
    memset(model, 0, model_len);
    fseek(fp, 0, SEEK_SET);
    if (model_len != fread(model, 1, model_len, fp)) {
        std::cerr << "Failed to read " << lr_model << std::endl;
        fclose(fp);
        free(model);
        return nullptr;
    }

    int model_len_out = (int)((model_len - 10));
    std::cout << model_len_out << std::endl;
    //必须多申请一位内存，存储\0，否则有时候解析json时会继续往后读内存，造成解析错误。具体原因不明。
    unsigned char* model_out = (unsigned char*)malloc(model_len_out+1);
    memset(model_out, 0, model_len_out+1);
    for (int i = 0; i < model_len_out; i++) {
        model_out[i] = model[i + 5];
        for (int j = 0; j < 6; j++) {
            model_out[i] ^= p_onnx_key[j];
        }
    }
    fclose(fp);
    free(model);
    return model_out;
}


void save_prediction_results_by_txt(std::string file_name, std::vector<DetectRes> boxes){

    const int path_len = file_name.size();
    std::string txt_path = "txt/" + file_name.replace(path_len-4, 4, std::string(".txt"));

    FILE* fp = fopen(txt_path.c_str(), "w");
    for (auto& box: boxes) {
        fprintf(fp, "%d %.2f %.2f %.2f %.2f %.2f\n", box.classes, box.prob, box.seg_box_x, box.seg_box_y, box.seg_box_w, box.seg_box_h);
    }
    fclose(fp);
}

#endif
