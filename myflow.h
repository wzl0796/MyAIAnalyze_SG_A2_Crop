#ifndef MYFLOW_H
#define MYFLOW_H

#include "myparams.h"
#include <QByteArray>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfoList>
#include <QImage>
#include <QMap>
#include <QObject>
#include <QStorageInfo>
#include <QStringList>
#include <QtGui/private/qzipreader_p.h>
#include <QtGui/private/qzipwriter_p.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
#define MAX_STRING 8192 //! 定义单次写入日志文件的最大字符数

/*!
 * \brief 全局流程类
 */
class MyFlow {
public:
  MyFlow();

  uint crcFPGA(char *pData, int nLen);                  /*! CRC校验 */
  void msleep(int msecs);                               /*! 休眠函数 */
  void printInfo(QString str, bool bNecessary = false); /*! 打印信息 */
  void saveInfo(QString str);                           /*! 保存信息-测试使用 */
  QString getLog(void) { return m_strLog; }             /*! 获取日志 */
  void clearLog(void) { m_strLog.clear(); }             /*! 清空日志 */
  QByteArray packetData(int nModuleType, int nModuleAddr, int nCmd,
                        QByteArray data); /*! 数据打包，对应协议K类包 */
  QByteArray packetUpgradeData(int nModuleType, int nModuleAddr, int nCmd,
                               int nCount, QByteArray data);
  qint64 getDiskSpace(void);    /*! 获取磁盘空间 */
  QString getCmd(QString cmd);  /*! 获取命令-用于兼容多平台 */
  void createLabelImgDir(void); /*! 创建标记图像目录 */
  QStringList getModelLabelInfo();
  bool _zipReader(QString sFile, QString sDir);
  bool _zipWiter(QString sZipPath, QString sDir);
  void clearImage(const QString); /*! 删除图像 */

  /*! 读取Json文件并获取多个key对应的value（传出Map，返回成功状态） */
  bool getJsonValues(const QString &filePath, const QStringList &keys, QMap<QString, QString> &outValues);
  /*! 读取Json文件并获取多个key对应的value（重载版本，直接返回Map） */
  QMap<QString, QString> getJsonValues(const QString &filePath, const QStringList &keys);
  /*! 读取Json文件并获取多个key对应的value（输出为json对象） */
  bool getJsonValues(const QString &filePath, const QStringList &keys, json &outJson);
  /*! 解密 meyer 加密格式数据（明文数据原样保持不变） */
  void decryptMeyerData(QByteArray &data);
  /*! 从模型目录读取标签与模型类别（优先解析 config.json，不存在时回退读取 labels 和 *.txt） */
  bool loadModelMetaFromDir(const QString &dirPath, QString &outLabels, QString &outModelType);

private:
  QString m_strLog;
};

extern MyFlow gFlow;

#endif // MYFLOW_H
