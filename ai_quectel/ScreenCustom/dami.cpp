#include "AI.h"
#include "dami.h"

void ScreenCustom::DaMi::common_box_filter_by_wh_area(std::vector<BBox>& vecBoxes, float whRateThr, float areaThr, std::string materialType) {
    // 第二版，采用多标签，一级分类区分整米和碎米，二级分类碎米用面积阈值、梗籼用长宽比阈值
    // dhj新增内容：提取出框的长宽和长宽比，变成选碎和选梗籼通用程序。
    int del_flag;  // 删除框的标记
    for (int i = 0;i<vecBoxes.size();i++){
        float whrate = std::min(vecBoxes[i].ex_info[0], vecBoxes[i].ex_info[1])/std::max(vecBoxes[i].ex_info[0], vecBoxes[i].ex_info[1]);  // 长宽比
        float object_s = vecBoxes[i].bw*vecBoxes[i].bh;  // 框的面积

        del_flag=0;  // 每个框都要先置0
        if (materialType.compare("0")==0){
            // 选碎
            if (vecBoxes[i].label==1){del_flag=1;}  // 删除整米
            else {
                if (object_s>areaThr){del_flag=1;}   // 删除大面积碎米
            }
        }
        else if (materialType.compare("1")==0){
            // 选长
            if (vecBoxes[i].label==0){del_flag=1;}  // 删除碎米
            else{
                if (whrate>whRateThr){del_flag=1;}  // 删除圆粒
            }
        }
        else if (materialType.compare("2")==0){
            // 选圆
            if (vecBoxes[i].label==0){del_flag=1;}  // 删除碎米
            else{
                if (whrate<1-whRateThr){del_flag=1;}  // 1-whRateThr为了保持上位机逻辑一致
            }
        }
        else if (materialType.compare("3")==0){
            // 选长碎
            if (vecBoxes[i].label==0){
                // 碎米
                if (object_s>areaThr){
                    del_flag=1;
                }
            }  // 删除大碎米
            else{
                // 整米
                if (whrate>whRateThr){del_flag=1;}  // 删除圆粒
            }
        }
        else if (materialType.compare("4")==0){
            // 选圆碎
            if (vecBoxes[i].label==0){
                // 碎米
                if (object_s>areaThr){
                    del_flag=1;
                }
            }  // 删除大碎米
            else{
                if (whrate<1-whRateThr){del_flag=1;}// 删除长粒
            }
        }

        if (del_flag==1){
            vecBoxes.erase(vecBoxes.begin()+i);
            i--;
        }
    }
}