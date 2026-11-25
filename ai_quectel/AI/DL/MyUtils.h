#ifndef _H_MYUTIL
#define _H_MYUTIL

#include <iostream>
#include "stdio.h"
#include "string.h"

#include <unordered_map>
#include <vector>
#include <opencv2/opencv.hpp>

#include "../zdl/DlSystem/UserBufferMap.hpp"
#include "../zdl/DlSystem/IUserBuffer.hpp"

#define MAX_CONFIG_FILE_SIZE 4096

using std::vector;
using std::string;

int read_encrypted_file(const char* path, char* buffer, int buffer_len);

void strip(string &str);

string get_sub_string(string str, unsigned int start, unsigned int end);

void split(std::vector<std::string>& result, std::string str, char delimiter, bool use_strip=false);

int parse_config(const char* config_path, std::unordered_map<string, vector<string>> &kmap);

class MyLayer {
public:
    MyLayer(const char* name, zdl::DlSystem::UserBufferMap& out_map, std::unordered_map <std::string, std::vector<uint8_t>>& out_buf);
    double readFp32Data(size_t index);
    uint8_t readInt8Data(size_t index);
    inline double qint8ToFp32(uint8_t value) {return (static_cast<double>(value) - stepExactly0) * quanStepSize;};
    inline uint8_t* getQDataPointer(){return p_u8data;};
private:
    double stepExactly0;
    double quanStepSize;
    uint8_t* p_u8data;
    size_t m_dataSize;
};

#endif