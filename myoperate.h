#ifndef MYOPERATE_H
#define MYOPERATE_H

//#ifdef Q_OS_UNIX
#include "../ai_quectel/zdl/opencv2/opencv.hpp"
using namespace cv;
//#endif

#include <QObject>
#include <QString>
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QImage>
#include <QProcess>
#include <QDebug>
#include "myparams.h"
#include "myflow.h"

/*!
 * \enum 枚举状态反馈
 */
enum {
    STAT_OK = 1,    /*! 成功 */
    STAT_FAILED,    /*! 失败 */
    STAT_DOING,     /*! 执行中 */
    STAT_NO_UDISK,  /*! 未检测到U盘 */
    STAT_NO_FILE,   /*! 无相关文件 */

    STAT_CONVERT = 1,       /*! 图像转换 */
    STAT_COMPRESS_EXPORT,   /*! 文件压缩及导出 */
    STAT_COMPRESS           /*! 文件压缩中 */
};

/*!
 * \brief 图像操作类
 */
class MyOperate : public QObject
{
    Q_OBJECT
public:
    explicit MyOperate(QObject *parent = nullptr);
    ~MyOperate() {delete m_pImg;}
    bool isFree(void) {return m_bFree;}

signals:
    void sigOpModelUpgradeOk(short);
    void sigOpLookupOK();

public slots:
    void sltInitProcess(void);  /*! 槽：初始化进程 */
    void sltSaveRaw(int nWid, int nHei, bool checkBg);/*! 槽：保存原始图像 */
#ifdef Q_OS_UNIX
    void sltSaveLabel(cv::Mat img, QVector<struMaterial > vMat);    /*! 槽：保存标记图像 */
#endif
    void sltExecOperate(int nType);     /*! 槽：执行操作 */
    void sltShellFinished(int nExit);   /*! 槽：shell脚本执行结束 */

private:
    void _convertImage(void);   /*! 图像转换 */
    void _upgradeModelLocal(void);      /*! 从本地读取升级文件 */
    void _compressImage(void);  /*! 图像压缩 */
    int _isBackgroundImage(char *array, int nSize, int pixelBias);   /*! 判断当前图片是否为背景图 */
#ifdef Q_OS_UNIX
    Scalar _getColor(int nIdx); /*! 获取绘图颜色 */
#endif
private:
    uchar *m_pImg;
    QProcess *m_shell;
    bool m_bFree = true;
#ifdef Q_OS_UNIX
    QVector<Scalar > m_vColor;
#endif
};

#endif // MYOPERATE_H
