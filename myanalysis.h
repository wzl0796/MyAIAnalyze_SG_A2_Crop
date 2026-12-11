#ifndef MYANALYSIS_H
#define MYANALYSIS_H

#include <QObject>
#include <QUdpSocket>
#include <QProcess>
#include <QCryptographicHash>
#include "myparams.h"
#include "myflow.h"

/** 定义命令编码 */
#define CMD_IMAGE               0x0001
#define CMD_EJ_DATA             0x6001
#define CMD_RICE_ARITH_PARAM    0x0030           //大米算法参数
#define CMD_RICE_ARITH_PARAM2   0x0032           //大米算法参数2
#define CMD_RICE_ARITH_PARAM3   0x0037           //大米算法参数3
#define CMD_BROWN_ARITH_PARAM   0x0031           //糙米算法参数
#define CMD_PARBOIL_ARITH_PARAM 0x0033           //蒸谷米算法参数
#define CMD_PADDY_ARITH_PARAM   0x0034           //稻谷算法参数
#define CMD_PADDY_ARITH_PARAM2  0x0038           //稻谷算法参数
#define CMD_DEMESTICPADDY_ARITH 0x0035           //国内稻谷算法参数
#define CMD_DEMESTICPADDY_ARITH2 0x0036          //国内稻谷算法参数
#define CMD_VERSION             0x1000
#define CMD_WIPE                0x0027
#define CMD_BACKGROUND          0x4001
#define CMD_ONOFF               0x4100
#define CMD_ARITH_PARAMS        0x4101
#define CMD_ADV_PARAMS          0x4102
#define CMD_CHANNEL_INFO        0x4103
#define CMD_SYSTEM_TIME         0x4104
#define CMD_MODEL_MODE          0x4105
#define CMD_MODEL_INFO          0x4106
#define CMD_LOOKUP_FILE         0x4107
#define CMD_UPGRADE_APP         0x4108
#define CMD_UPGRADE_MODEL       0x4109
#define CMD_EXPORT_IMG          0x410A
#define CMD_SHUTDOWN            0x410B
#define CMD_CLEAR_DATA          0x410C
#define CMD_EXPORT_LOG          0x410D
#define CMD_STATE_QUERY         0x410F
#define CMD_MODEL_LABELS        0x4110
#define CMD_ARITH_PARAMS2       0x4111
#define CMD_MACHINE             0x4112
#define CMD_ADV_PARAMS2         0x4115
#define CMD_UPGRADE_TYPE        0x4116
#define CMD_MODEL_DEL           0x4119           //! 模型删除(稻谷)
#define CMD_LAB_PROPORITY       0x4150           //! 标签优先级

#define CMD_UPGRADE_FILE_INFO   0x4118
#define CMD_SET_IP              0x4120
#define CMD_LABEL_IMG_SAVE_EN   0x4121
#define CMD_LABEL_AND_OR        0x4130
#define CMD_STATISTIC_QUERY     0x4133
#define CMD_ARITH_PARAMS3       0x4136           //SOC 后15个标签阈值参数
#define CMD_LABEL_AND_OR2       0x4137           //SOC 上下视标签与或参数2(后15个)

#define CMD_UPLOAD_IMAGE        0x4140
#define CMD_UPGRADE_TRANS       0x4141
#define CMD_SHAPE_PARAMS        0x4143
#define CMD_LABEL_RESIZE_RATIO  0x4144
#define CMD_LABEL_RESIZE_RATIO2  0x4145
#define CMD_LABEL_FGPA          0x4146
#define CMD_SIM_STATE           0X4201

#define CMD_UPGRADE_STATE_QUERY 0x4117
#define CMD_UPGRADE_FGPA_FAC    0x1004
#define CMD_UPGRADE_FGPA_USER   0x1003
#define CMD_TRANSFILE_PAGE      0x1005
#define CMD_TRANSFILE           0x1006
#define CMD_COMBINE_ARITH       0x406E

#define PRINT_CMD           0
#define PRINT_LEN           48
#define MBYTES              (1024 * 1024)   //! 定义MB
#define GBYTES              (1024 * 1024 * 1024)

#define LOG_PKT_LEN         1288
#define LOG_PKT_VALID_LEN   1282
#define PKT_SIZE_UPLOAD_IMAGE   61470
#define DATA_SIZE_UPLOAD_IMAGE  61440
#define DATA_SIZE_STATISTICS   120

#define FILE_SIZE_8M    (8*1024*1024)
#define FILE_SIZE_4M    (4*1024*1024)
#define FILE_SIZE_2M    (2*1024*1024)
#define FILE_SIZE_1M    (1*1024*1024)
#define FILE_SIZE_512K  (512*1024)
#define FILE_SIZE_256K  (256*1024)

#define TMP_FILE            HOME "tmp"
#define TMP_ZIP_FILE        HOME "tmp.zip"
#define APP_FLLE            HOME "meyer.bin"

/*!
 * \enum 枚举升级类型
 */
enum {
    UPGRADE_APP = 0,    /*! 升级软件 */
    UPGRADE_MODEL       /*! 升级模型 */
};

/*!
 * \enum 枚举升级结果
 */
enum {
    UPGRADE_NULL = 0,           /*! 初始状态 */
    UPGRADE_OK,                 /*! 成功 */
    UPGRADE_FILE_REPLACE_FAILED,/*! 文件替换失败 */
    UPGRADE_FILE_LACK,          /*! 文件数据包缺失 */
    UPGRADE_FILE_VERTIFY_FAILED /*! 文件验证失败 */
};

/*!
 * \brief 命令解析类
 */
class MyAnalysis : public QObject
{
    Q_OBJECT
public:
    explicit MyAnalysis(QObject *parent = nullptr);

signals:
    void sigStartFeeder(void);  /*! 信号：开启供料 */
    void sigResetChannel(void); /*! 信号：像元重置 */
    void sigExecOperate(int);   /*! 信号：执行操作 */
    void sigModelMode(short);     /*! 信号：加载模型 */
    void sigDelModel(short);      /*! 信号：删除模型 */
    void sigResetThreshold(void);   /*! 信号：重置阈值 */
    void sigSendUsbData(char*, int); // 信号：通过USB发送数据
    void sigSetPackLen(int);
    void sigSetThreadRunStatus(bool);
    void sigResetThreadQueue(); /*! 信号：开始检测，重置 */
    void sigClearUDPData();     /*! 信号：清空UDP数据 */
    void sigSimulate(void);     /*! 信号：仿真 */

public slots:
    void sltInitSocket(void);   /*! 槽：初始化socket */
    void sltReadData(void);     /*! 槽：读取UDP命令数据 */
    void sltLookupOk(void);     /*! 槽：模型遍历成功 */
    void sltReciveCommand(uchar*, int); // 接收指令数据

private:
    void _analysisOnOff(QByteArray array);      /*! 解析开关供料 */
    void _analysisArithParams(QByteArray array);/*! 解析算法参数 */
    void _analysisArithParamsLast(QByteArray array);
    void _analysisArithParams2(QByteArray array);   /*! 解析算法参数2 */
    void _analysisAdvParams(QByteArray array);  /*! 解析高级参数 */
    void _analysisAdvParams2(QByteArray array);
    void _analysisChannel(QByteArray array);    /*! 解析像元信息 */
    void _analysisVersion(QByteArray array);    /*! 解析版本 */
    void _analysisExportImg(QByteArray array);  /*! 导出图片 */
    void _analysisExportLog(void);              /*! 导出日志 */
    void _analysisState(void);                  /*! 状态反馈 */
    void _analysisShutdown(void);               /*! 关机 */
    void _analysisSystemTime(QByteArray array); /*! 解析系统时间 */
    void _analysisModelMode(QByteArray array);  /*! 模型切换 */
    void _analysisModelInfo(QByteArray array);  /*! 模型信息 */
    void _analysisDelModel(QByteArray array);   /*! 模型删除(稻谷) */
    void _analysisModelLabels(QByteArray array);/*! 模型信息 */
    void _analysisLookupFile(QByteArray array); /*! 文件查找 */
    void _analysisMachine(QByteArray array);    /*! 文件查找 */
    void _analysisClearData(void);              /*! 清空数据 */
    void _analysisSetIP(QByteArray array);      /*! 设置IP */
    void _analysisUpgradeType(QByteArray array);    /*! 升级类型 */
    void _analysisUpgradeStateQuery(void);      /*! 升级状态查询 */
    void _analysisUpgradeFileInfo(QByteArray array);/*! 升级文件信息 */
    void _analysisUpgradeData(QByteArray array);    /*! 升级数据 */
    void _analysisUpgradeData_USB(QByteArray array);
    void _analysisUpgradeModel(QByteArray array);   /*! 升级模型 */
    void _analysisLabelAndOr(QByteArray array); /*! 标签与或 */
    void _analysisLabelAndOr2(QByteArray array); /*! 标签与或 */
    void _analysisBackground(QByteArray array);     /*! 背景信息 */
    void _analysisModelHeight(QByteArray array);    /*! 模型高度 */
    void _analysisUploadImage(QByteArray array);    /*! 图像上传 */
    void _analysisTransFilePage();
    void _analysisLabelResizeRatio(QByteArray array); /*! 标签框缩放比例 */
    void _analysisLabelResizeRatio2(QByteArray array);
    void _analysisLabelFPAG(QByteArray array);
    void _analysisCombineFPAGArith(QByteArray array);
    void _analysisShapeParams(QByteArray array);
    void _analysisStatisticQuery(QByteArray array);
    void _analysisWipe(QByteArray array);
    void _analysisLabelImgSaveEn(QByteArray array);
    void _analysisRiceArithData(QByteArray array);    /*! 解析大米算法参数 */
    void _analysisRiceArithData2(QByteArray array);   /*! 解析大米算法参数 */
    void _analysisRiceArithData3(QByteArray array);   /*! 解析大米算法参数 */
    void _analysisParboilArithData(QByteArray array); /*! 解析蒸谷米算法参数 */
    void _analysisBrownArithData(QByteArray array);   /*! 解析糙米算法参数 */
    void _analysisPaddyArithData(QByteArray array);   /*! 稻谷信息 */
    void _analysisPaddyArithData2(QByteArray array);  /*! 稻谷信息 */
    void _analysisDemesticPaddyArithData(QByteArray array);/*! 国内稻谷算法参数 */
    void _analysisDemesticPaddyArithData2(QByteArray array);/*! 国内稻谷算法参数 */
    void _analysisSimState(QByteArray array);         /*! 解析仿真状态 */
    void _analysisLabPropority(QByteArray array);  /*! 解析标签优先级*/

    void _printPacket(QByteArray pkt);      /*! 打印数据包 */
    QByteArray _getByteArray(int nSize);    /*! 获取空的字符数组 */
    void _createLabelImgDir(void);          /*! 创建标记图像目录 */
    void _deleteOldLabelImgDir(void);       /*! 删除旧标记图像目录 */
    void _resetgUpgradeInfo(void);          /*! 重置升级信息 */
    void _sendLog(void);                    /*! 发送日志 */
    void _sendLogPacket(int nTotal, int nId, QByteArray data);  /*! 发送日志-单个包 */
    void _writeData(int nCmd, QByteArray data); /*! 命令回包 */
    void _sendUnusedPacket();

    void _handleCommand(QByteArray array);
    bool _copyModelToCnfDir(void);          /*! 拷贝模型至cnf目录 */
    bool removeOldModelAndCnf(QString, QString); /*! 替换模型文件 */

private:
    QUdpSocket *m_socket;
    int m_nOnOff = OFF;
    uchar m_nSerialNum = 255;
    int m_nCmd = 0x00;
    int m_nAddr = 0x00;
    int m_nAddrOri = 0x00;
    QStringList  strLst;
    //! 文件升级
    int m_nFileCount = 0;
    int m_nFileIndex = 0;
    bool m_bFileComplete = false;
    int m_nUpgradeStat = UPGRADE_NULL;
    bool m_bFirst = true;

    QByteArray m_data;
};

#endif // MYANALYSIS_H
