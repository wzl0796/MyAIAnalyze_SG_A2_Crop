#include "MyUtils.h"

int read_encrypted_file(const char* path, char* buffer, int buffer_len) {
    FILE* fp = fopen(path, "rb");
    if (fp == nullptr) {
        printf("open file failed: %s\n", path);
        return -1;
    }

    fseek(fp, 0, SEEK_END);
    int read_length = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    char* read_buffer = new char[read_length];
    if (read_length != fread(read_buffer, 1, read_length, fp)) {
        printf("fread file failed: %s\n", path);
        fclose(fp);
        return -1;
    }
    fclose(fp);

    if (read_length > buffer_len) {
        printf("buffer size is too small: %d vs %d\n", buffer_len, read_length);
        return -1;
    }

    bool is_encrypted = false;

    char head[6] = {0};
    char tail[6] = {0};
    memcpy(&head[0], &read_buffer[0], 5);
    memcpy(&tail[0], &read_buffer[read_length-5], 5);
    if (strcmp(&head[0], "meyer") == 0 && strcmp(&tail[0], "meyer") == 0) {
        printf("file(%s, %d Bytes) is encrypted\n", path, read_length);
        is_encrypted = true;
    }
    else {
        printf("file(%s, %d Bytes) is not encrypted\n", path, read_length);
    }

    int file_len = read_length;
    if (is_encrypted) {
        file_len = read_length - 10;
        const char arr_key[6] = {0xA2, 0xB2, 0x12, 0x24, 0x33, 0x66};
        for (int i=0; i < file_len; i++) {
            buffer[i] = read_buffer[i+5];
            for (int j=0; j<6; j++) {
                buffer[i] ^= arr_key[j];
            }
        }
    }
    else {
        for (int i=0; i<read_length; i++) {
            buffer[i] = read_buffer[i];
        }
    }

    delete[] read_buffer;
    return file_len;
}


void strip(string &str) {
    int len = str.length();
    char* cstr = new char[len+1];
    memset(cstr, 0, len+1);
    int j = 0;
    for (int i=0; i<len; i++) {
        if (str[i] == ' ') continue;
        if (str[i] == '\t') continue;
        if (str[i] == '\n') continue;
        cstr[j++] = str[i];
    }

    str = string(cstr);
    delete [] cstr;
}

string get_sub_string(string str, unsigned int start, unsigned int end) {

    if (start > str.length()) return string("");
    if (end > str.length()) end = str.length();
    if (end <= start) return string("");

    char* cstr = new char[str.length()];
    memset(cstr, 0, str.length());
    memcpy(cstr, str.c_str()+start, end-start);
    string str2(cstr);
    delete [] cstr;
    return str2;
}

void split(std::vector<std::string>& result, std::string str, char delimiter, bool use_strip) {
    result.clear();
    int left = 0;
    bool flag = false;
    for (int i = 0; i < str.length(); i++) {
        if (str[i] == delimiter) {
            if (i > left) {
                result.push_back(get_sub_string(str, left, i));
            }
            left = i + 1;
            flag = true;
        }
    }

    if (!flag) {
        result.push_back(str);
    } else {
        if (left < str.length()) {
            result.push_back(get_sub_string(str, left, str.length()));
        }
    }
    if (use_strip) {
        for (auto &s: result) {
            strip(s);
        }
    }
}

int parse_config(const char* config_path, std::unordered_map<string, vector<string>> &kmap) {

    if (nullptr == config_path) {
        return 0;
    }

    FILE* fp = fopen(config_path, "rb");
    if (!fp) {
        printf("File not exist: %s\n", config_path);
        return 0;
    }

    char* buffer = new char[MAX_CONFIG_FILE_SIZE];
    int len = read_encrypted_file(config_path, buffer, MAX_CONFIG_FILE_SIZE);
    if (len <= 0) {
        printf("File error or empty\n");
        return 0;
    }

    vector<string> lines;
    split(lines, string(buffer), '\n');
    for (auto line : lines) {
        strip(line);
        int annotation_index = line.find('#');
        if (annotation_index >= 0) {
            line = get_sub_string(line, 0, annotation_index);
            if (line.length() == 0) continue;
        }

        vector<string> line_content;
        split(line_content, line, ':');

        if (line_content.size() != 2) continue;
        strip(line_content[0]);
        vector<string> values;
        split(values, line_content[1], ',', true);
        // kmap.insert(std::pair<string, vector<string>>(line_content[0], values));
        kmap[line_content[0]] = values;

    }

    delete[] buffer;
    return 1;
}

MyLayer::MyLayer(const char* name, zdl::DlSystem::UserBufferMap& out_map, std::unordered_map <std::string, std::vector<uint8_t>>& out_buf){
        zdl::DlSystem::UserBufferEncodingTfN ubetfN = dynamic_cast<zdl::DlSystem::UserBufferEncodingTfN &>(out_map.getUserBuffer(name)->getEncoding());
        stepExactly0 = static_cast<double>(ubetfN.getStepExactly0());
        quanStepSize = static_cast<double>(ubetfN.getQuantizedStepSize());
        
        std::vector<uint8_t>& vecData = out_buf.at(name);
        p_u8data = vecData.data();
        m_dataSize = vecData.size();
}

double MyLayer::readFp32Data(size_t index) {
    if (index >= m_dataSize) {
        printf("readDqData Out of Range: %lu vs %lu\n", index, m_dataSize);
        return -1;
    }
    return (static_cast<double>(p_u8data[index]) - stepExactly0) * quanStepSize;
}

uint8_t MyLayer::readInt8Data(size_t index) {
    if (index >= m_dataSize) {
        printf("readDqData Out of Range: %lu vs %lu\n", index, m_dataSize);
        return -1;
    }
    return p_u8data[index];
}