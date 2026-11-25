#include "dami_cp.h"

/**
 * 大米检测加量化模型定制后处理示例
 * 通过配置文件控制后处理过程
 * 优点是通过配置文件即可指定需要的后处理类型，同一个神经网络允许使用不同的后处理方式。
 * 缺点是与模型绑定，不支持屏幕下发参数控制。
**/
void CP::DaMi::quanLsRateFilter(std::unordered_map<std::string, std::vector<std::string>>& mapConfig, std::vector<BBox>& vecBoxes) {
    std::string materialType = mapConfig["materialType"][0];
    float areaThr = atof(mapConfig["areaThr"][0].c_str());
    float slRateThr = atof(mapConfig["slRateThr"][0].c_str());
    
    int del_flag;  // 删除框的标记
    for (int i = 0;i<vecBoxes.size();i++){
        float slRate = std::min(vecBoxes[i].ex_info[0], vecBoxes[i].ex_info[1])/std::max(vecBoxes[i].ex_info[0], vecBoxes[i].ex_info[1]);  // 长宽比
        float object_s = vecBoxes[i].bw*vecBoxes[i].bh;  // 框的面积

        del_flag=0;  // 每个框都要先置0
        if (materialType.compare("0")==0){
            // 选碎
            if (object_s>areaThr){del_flag=1;}   // 删除整米
        }
        else if (materialType.compare("1")==0){
            // 选长
            if (slRate>slRateThr){del_flag=1;}  // 删除圆粒
        }
        else if (materialType.compare("2")==0){
            // 选圆
            if (slRate<1-slRateThr){del_flag=1;}  // 1-slRateThr为了保持上位机逻辑一致
        }
        else if (materialType.compare("3")==0){
            // 选长碎
            if (slRate>slRateThr || object_s>areaThr){del_flag=1;}
        }
        else if (materialType.compare("4")==0){
            // 选圆碎
            if (slRate<1-slRateThr || object_s>areaThr){del_flag=1;}
        }

        if (del_flag==1){
            vecBoxes.erase(vecBoxes.begin()+i);
            i--;
        }
    }
}