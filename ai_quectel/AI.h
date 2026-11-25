#ifndef _H_AI
#define _H_AI

#define PLATFORM_560D

#include "../myparams.h"

#include <iostream>
#include "stdio.h"
#include "string.h"
#include <unordered_map>
#include <vector>
#include <opencv2/opencv.hpp>

#define MAX_EXTRA_INFO_NUM 4 // Box支持的最大额外信息数量
#define MAX_MODEL_FILE_SIZE 30*1024*1024 // 模型文件最大字节数
#define MAX_CLASSES_NUM 30 // 未知情况下最大类别数量

// 可选项中的 yes 和 no
#define CONFIG_OPTION_YES "1"
#define CONFIG_OPTION_NO "0"

// 配置文件中的必需关键字
#define CONFIG_K_MODELTYPE "MODEL_TYPE" // 模型类型 参见下方支持的算法类型
#define CONFIG_K_PLATFORM "PLATFORM"
// #define CONFIG_K_OUTTYPE "OUT_TYPE"
#define CONFIG_K_INODES "SNPE_IN_NODES"
#define CONFIG_K_OUTNODES "SNPE_OUT_NODES"

#define CONFIG_K_INPUTBUFFER "INPUT_BUFFER" // 模型输入缓存，构建大图进行推理
#define CONFIG_K_FASTPOSTPROCESS "FAST_POST_PROCESS" // 快速后处理

#define CONFIG_K_DET_ANCHORS "DET_ANCHORS" // 检测的Anchors值

#define CONFIG_K_INSSEG_NFGMASK "INSSEG_NFGMASKCH" // 实例分割前景掩码通道数 n_fg_mask_ch

#define CONFIG_K_CUSTOMPROCESS "CUSTOM_PROCESS" // 定制化后处理
#define CONFIG_K_OPTIONALFUNC "OPTIONAL_FUNC" // 可选功能

#define CONFIG_K_DAMI_MATERIAL "MATERIAL_TYPE" // 大米选粳籼、整碎用

//#define CONFIG_K_MYFV_B1_MATERIAL "B1_MATERIAL_TYPE" // B1分析仪物糙米段、抛光和色选段

// 衍生模型依赖的关键字
#define CONFIG_K_QUAN_NUM "DET_QUAN_NUM"

//葵花定制
#define CONFIG_K_KHXSTX_IGNORE_NAMES "KHXSTX_IGNORE_NAMES"

// 配置文件内容缺省时的默认值
#define CONFIG_DEFAULT_MODELTYPE AIMODEL_DETECT // 默认使用基础检测模型
#define CONFIG_DEFAULT_PLATFORM "560D"
// #define CONFIG_DEFAULT_OUTTYPE "Box"
#define CONFIG_DEFAULT_INODES "images"
#define CONFIG_DEFAULT_OUTNODES "270,358,446"

/**
 *  支持的算法类型
 * 1、基础算法：
 *    在功能上非常基础，适合作为其他算法的父类，例如 基础检测、基础分割
 *    或者算法本身较为复杂且拓展性较大，不适合作为衍生方法维护，例如 实例分割
 *    每个基础算法在AI目录下单独创建文件夹，放置本身和衍生代码
 * 2、衍生算法：
 *    作为基础算法功能上的衍生，可以继续派生子类，例如：检测加量化、分割加回归
 *    如果本身复杂度较高，可以考虑提升为基础算法从而单独维护
 *    衍生算法代码放置在父类所在文件夹中
 *    一般情况下，衍生算法输出类型与父类一致，尽量使用已有输出类型。
 * 
 * 命名：基础算法命名需简洁明确，衍生算法命名需体现父类算法内容，具体参考下面的预定义和命名
 * 下方注释需简要说明算法功能以便区分，更具体的实现需在源码中注释
 * 
**/
// 基础算法
#define AIMODEL_TEST "AiBase" // 基础AI模型，不支持具体细节，仅用来测试推理耗时
#define AIMODEL_DETECT "Det" // 基础检测算法 返回Box数据，3尺度输出，每个尺度3个Anchor
#define AIMODEL_SEGMENT "Seg" // 基础分割算法 返回Mat数据，返回1/2长、宽的Mat结果
#define AIMODEL_ISTANCESEG "InstanceSeg" // 基础实例分割算法 返回vector<Mat>
#define AIMODEL_CLS "CLS" // // 基础分类算法，需与其他算法配合使用
// 派生算法
#define AIMODEL_DET_QUAN "Det_Quan" // 检测加量化，在检测框基础上额外返回长短边长、面积等量化信息
#define AIMODEL_DET_QUAN_9OUT "Det_Quan_9out" // 检测加量化输出解耦版本
#define AIMODEL_SEG_REG "Seg_Reg" // 分割加回归，在分割基础上同时提供物料边缘的预测
#define AIMODEL_SEG_QUAN "Seg_Quan" // 分割加量化，根据量化结果过滤分割结果
#define AIMODEL_REG "Reg"

// 定制算法
#define AIMODEL_CS_KUIHUA_XSTX "Cs_Det_KHXSTX" // 定制检测算法，葵花形色同选

//设置参数时的关键字
enum class SET_PARAM {
    IMG_NEWROWS = 0, // 上位机单次输入数据的新数据行数
    IMG_CROSSROWS, // 上位机输入数据的保留行数
    DET_SCORETHRESH, // 用来调整检测框得分阈值
    DET_SHRINKBOX, // 用来调节Box长宽的缩放系数
    DET_IOUTHRESH, // 用来调节NMS过程重叠框过滤阈值
    DET_GROUP, // 用来划分NMS互斥组
    SEG_NCLASSES, // 用来设置分割模型的类别数
    SEGREG_REGTHRESH, // 用来调节分割加回归中回归边缘的阈值
    SEGREG_BADPOINTNUM, // 用来调节分割加回归中与传统结合时坏点数量阈值
    SEGQUAN_QUANTHRESH, // 用来调节分割加量化的量化阈值
    INSSEG_MASKTRHESH, // 实例分割前景阈值
    CLS_INWIDTH, // 分类输入图片宽度
    CLS_INHEIGHT, // 分类输入图片高度
    USEFPGA, // 用来指定是否使用FPGA传统算法
    FPGADATA, // 用来传入FPGA传统算法的预测数据
    DEBUG, // 用来debug，传递参数
    SHAPE_SELECT_FLAG
};

// 获取参数时的关键字
enum class GET_PARAM {
    IMG_NEWROWS = 0, // 上位机单次输入数据的新数据行数
    IMG_CROSSROWS, // 上位机输入数据的保留行数
    IMG_COLS,           // 上位机输入图片宽度
    IMG_SIZE,           // 上位机输入图片尺寸
    USE_INPUT_BUFFER, // 使用缓冲区进行大图识别
    DET_NCLASS, // 获取检测类别数
    SEG_NCLASS, // 获取分割模型类别数
    SEG_OUTHEIGHT, // 获取分割模型输出高度
    SEG_OUTWIDTH, // 获取分割模型输出宽度
    SEGREG_REGMAT, // 分割加回归获取回归边缘MAT
    REG_SCALE_RATE, // 回归模型输出的缩放比例
    DEBUG, // 用来debug，接收参数
    SHAPE_SELECT_FLAG
};

// 输出类型
enum class OUT_TYPE{
    Empty = 0, // AIBASE用，无输出
    BOX, // 输出候选框
    MAT, // 输出MAT
    VECBOXMAT, // 输出vector<Box>, vector<Mat> 
};

struct BBox
{
   int cx; // cenetr point
   int cy; // 
   int bw; // box width
   int bh; // box height
   float prob; // ori_prob * conf，对应上位机灵敏度
   int label; // 标签
   float ex_info[MAX_EXTRA_INFO_NUM]; // 额外信息，用于存储 旋转角度、量化长宽、面积等自行指定的值
};

typedef enum {
    B1_MAT_BROWN,   //砻谷段-糙米
    B1_MAT_RICE     //抛光色选段
}B1_MATERIAL_TYPE;

//碾米段使用大米分割模型
#define USE_RICESG

#ifdef USE_RICESG
enum RiceSg{
    SG_Embroy = 1,
    SG_Lesion,
    SG_Line,
    SG_White
};
#else
enum MillSg{
    SG_Embroy = 1,
    SG_Line,
    SG_Lesion,
    SG_White
};
#endif

float sigmoid(double x);

float inv_sigmoid(double x);

#endif
