#include "myoperate.h"
#include <sys/syscall.h>
#include "sched.h"
#include <unistd.h>
/*!
 * \brief 图像操作类
 * \param parent
 */
MyOperate::MyOperate(QObject *parent) : QObject(parent)
{
    if (!QDir(IMG_DIR).exists()) {
        QDir dir;
        if (!dir.mkdir(IMG_DIR)) {
            qDebug("[ERR]: Failed to create directory for saving image!");
        }
    }
}

/*!
 * \brief 槽：初始化进程
 */
void MyOperate::sltInitProcess()
{
#if 1
    cpu_set_t mask;
    CPU_ZERO(&mask);
    CPU_SET(5, &mask);
    pid_t tid = static_cast<pid_t>(syscall(SYS_gettid));
    int syscallres = sched_setaffinity(tid, sizeof(mask), &mask);
    if (syscallres) {
        printf("Failed to set affinity, cpu=5\n");
    }
#endif

    m_shell = new QProcess;
    connect(m_shell, SIGNAL(finished(int)), this, SLOT(sltShellFinished(int)));
}

/*!
 * \brief 槽：保存原始图像
 * \param pImg：图像数据
 * \param nWid：图像宽
 * \param nHei：图像高
 */
void MyOperate::sltSaveRaw(int nWid, int nHei, bool checkBg)
{
    Q_UNUSED(nWid);
    Q_UNUSED(nHei);

    //! 判断磁盘空间
    if (gParams.bDiskIsFull) {
        gParams.bOpeFree = true;
        return;
    }

    for (int i = 0; i < gParams.nCamNum; i++) {
        if(checkBg){
            int materialCount = 0;//_isBackgroundImage(gBuffer.pSaveRawData[i], nSize, (gParams.pixelDepth - 3));
            if(materialCount == 0){                            //背景图
                if(gParams.nSaveBGCount > 0){
                    gParams.nSaveBGCount --;
                } else {
                    continue;
                }
            } else if(materialCount < gParams.nEffectMaterialPoint){  //不满足物料点数也不保存
                continue;
            }
        }

        QString sTime = QDateTime::currentDateTime().toString("yyyyMMddhhmmsszzz");
        QString name = QString("%1%2_%3_%4.raw").arg(IMG_DIR)
                        .arg(sTime).arg(gParams.nBoardAddr).arg(i);
//        QFile file(name);
//        if (file.open(QIODevice::WriteOnly)) {
//            file.write(gBuffer.pSaveRawData[i], nSize);
//            file.close();
//        }

#if SAVE_FPGA_BAD_POINT
            for(int n=0; n<gParams.nImgBadDataSize; n++){
                gBuffer.pSaveBadData[0][n] = (gBuffer.pSaveBadData[0][n] > 0) ? 255 : 0;
            }

            QString cname = QString("%1%2_%3_%4_ct.raw").arg(IMG_DIR)
                            .arg(sTime).arg(gParams.nBoardAddr).arg(i);
            QFile fileC(cname);
            if (fileC.open(QIODevice::WriteOnly)) {
                fileC.write(gBuffer.pSaveBadData[i], gParams.nImgBadDataSize);
                fileC.close();
            }
#endif

    }
    gParams.bOpeFree = true;
}

/*!
 * \brief 槽：保存标记图像
 * \param image
 */
#ifdef Q_OS_UNIX
void MyOperate::sltSaveLabel(cv::Mat image, QVector<struMaterial> vMaterial )
{
    //! 判断磁盘空间
    if (gParams.bDiskIsFull) {
        return;
    }
    QString sTime = QDateTime::currentDateTime().toString("yyyyMMddhhmmsszzz");

    cv::cvtColor(image, image, cv::COLOR_RGB2BGR);
    QString name = QString("%1%2_%3.bmp").arg(IMG_DIR)
            .arg(sTime).arg(gParams.nBoardAddr);;

    foreach (struMaterial mat, vMaterial) {
        QRect rect = mat.rect;
        rectangle(image, Point(rect.left(), rect.top()), Point(rect.right(), rect.bottom()), Scalar(0, 0, 255), 2);
        char info[10];
        sprintf(info, "%d %.2f", mat.nLbl, mat.fCons);
        putText(image, info, Point(rect.left(), rect.bottom()), FONT_HERSHEY_SIMPLEX, 0.8, _getColor(mat.nLbl), 2);
    }

    imwrite(name.toStdString(), image);

    //save FPGA result
#if SAVE_FPGA_BAD_POINT
            for(int n=0; n<gParams.nImgBadDataSize; n++){
                gBuffer.pSaveBadData[0][n] = (gBuffer.pSaveBadData[0][n] > 0) ? 255 : 0;
            }

            QString cname = QString("%1%2_%3_ct.raw").arg(IMG_DIR)
                            .arg(sTime).arg(gParams.nBoardAddr);
            QFile fileC(cname);
            if (fileC.open(QIODevice::WriteOnly)) {
                fileC.write(gBuffer.pSaveBadData[0], gParams.nImgBadDataSize);
                fileC.close();
            }
#endif
}
#endif

/*!
 * \brief 槽：执行操作
 * \param nType：操作类型
 */
void MyOperate::sltExecOperate(int nType)
{
    if (nType >= OP_TYPE) {
        gParams.nOpStat = STAT_FAILED;
        return;
    }
    gParams.nOpType = nType;
    gParams.nOpStat = STAT_DOING;
    gParams.nExportStat = 0;
    gParams.nConvertPercent = 0;

    //! 若导出图片需先完成图片转换
    if (nType == OP_EXPORT_IMG || nType == OP_EXPORT_IMG_REMOTE) {
        gParams.nExportStat = STAT_CONVERT;
        _convertImage();
#ifdef ROCKCHIP
        _compressImage();
        return;
#elif defined QUECTEL
        _compressImage();
        return;
#else
        printf("--_convertImage  end---\n");
        fflush(0);

       _compressImage();
        if (nType == OP_EXPORT_IMG_REMOTE) {
            gParams.nOpStat = STAT_OK;
            return;
        }

        printf("--_compressImage  end---\n");
        fflush(0);
#endif
        gParams.nExportStat = STAT_COMPRESS_EXPORT;
    }

    //! 执行脚本文件action.sh，脚本返回值说明：
    //! 0：成功
    //! 1：参数异常
    //! 2：未检测到U盘
    //! 3：无相关文件
    //! 4：操作失败
    //! 其它：失败
    QStringList strList;
    strList << "upgrade_app" << "upgrade_model" << "export_image"
            << "export_log" << "lookup_file" << "upgrade_model_local"
            << "" << "copy_file";
    QString param1, param2;
    switch (nType) {
    case OP_UPGRADE_APP:
        param1 = gParams.upgradeFile;
        break;
    case OP_UPGRADE_MODEL:
        param1 = gParams.upgradeFile;
        param2 = QString("%1Model%2").arg(CNF_DIR).arg(gParams.upgradeModelId);
        break;
    case OP_LOOKUP_FILE:
        param1 = gParams.lookupType;
        break;
    case OP_UPGRADE_MODEL_LOCAL:
        param1 = QString("%1").arg(gParams.upgradeModelId);
        break;
    case OP_COPY_FILE:
        param1 = gParams.upgradeFile;
        break;
    default:
        break;
    }

    m_shell->start("./action.sh", QStringList() << strList[nType] << param1 << param2);

    int nTimeout = (nType == OP_EXPORT_IMG) ? (8*60*1000) : (10*1000);
    if (!m_shell->waitForFinished(nTimeout)) {
        m_shell->kill();
    }
}

/*!
 * \brief 槽：shell脚本执行结束
 * \param nExit：脚本退出值
 */
void MyOperate::sltShellFinished(int nExit)
{
    if (nExit == 0) {
        gParams.nOpStat = STAT_OK;
        if (gParams.nOpType == OP_UPGRADE_MODEL
                || gParams.nOpType == OP_UPGRADE_MODEL_LOCAL) {
            emit sigOpModelUpgradeOk(gParams.struModeInfos.id);
        } else if (gParams.nOpType == OP_LOOKUP_FILE) {
            emit sigOpLookupOK();
        }
    } else if (nExit == 2) {
        gParams.nOpStat = STAT_NO_UDISK;
    } else if (nExit == 3) {
        gParams.nOpStat = STAT_NO_FILE;
    } else {
        gParams.nOpStat = STAT_FAILED;
    }
}

/*!
 * \brief 图像转换
 */
void MyOperate::_convertImage()
{
    int nProcessed = 0;
    QDir dir(IMG_DIR);
    QFileInfoList list = dir.entryInfoList(QStringList() << "*.raw");
    printf("-----rawListSize: %d----\n", list.size());
    fflush(0);
    foreach (QFileInfo info, list) {
        QString name = info.absoluteFilePath();
        if (name.contains("raw")) {
            QFile file(name);
            if (file.open(QIODevice::ReadOnly)) {
                QByteArray data = file.readAll();

#if SAVE_FPGA_BAD_POINT
                if(name.contains("ct")){
                    QImage image((uchar *)data.data(), gParams.resolution/gParams.nFPGABadDataR, gParams.nImgHei/gParams.nFPGABadDataR, QImage::Format_Grayscale8);
                    image.save(QString("%1.png").arg(name.remove(".raw")), "PNG", 50);
                    continue;
                }
#endif

                if(gParams.pixelDepth == 3){
                    QImage image((uchar *)data.data(), gParams.resolution, gParams.nImgHei, QImage::Format_RGB888);
                    image.save(QString("%1.png").arg(name.remove(".raw")), "PNG", 50);

                }else{
                    QByteArray RGBval;
                    RGBval.resize(gParams.resolution * gParams.nImgHei *3);
                    char *pRaw = data.data();
                    char *pVal = RGBval.data();
                    for(int hh = 0; hh < gParams.nImgHei; hh++){
                        for(int wid = 0; wid < gParams.resolution; wid++){

                            int tmpOffset = hh * gParams.resolution * 3;
                            pVal [tmpOffset + wid*3] = pRaw[hh * gParams.resolution * 4 + wid*4 + 1];
                            pVal [tmpOffset + wid*3 + 1] = pRaw[hh * gParams.resolution * 4 + wid*4 + 2];
                            pVal [tmpOffset + wid*3 + 2] = pRaw[hh * gParams.resolution * 4 + wid*4 + 3];
                        }
                    }
                    QImage image((uchar *)RGBval.data(), gParams.resolution, gParams.nImgHei, QImage::Format_RGB888);
                    image.save(QString("%1.png").arg(name.remove(".raw")), "PNG", 50);
                }
                file.close();
                file.remove();
            }
        }
        gParams.nConvertPercent = (100*(++nProcessed))/list.size();
    }

    //! 统计有效图片数量
    list = dir.entryInfoList(QStringList() << "*.bmp" << "*.png");
    gParams.nEffectImageCount = list.size();

    printf("-----_convertImage finished, nEffectImageCount: %d----\n", gParams.nEffectImageCount);
    fflush(0);
}


/*!
 * \brief 图像压缩
 */
void MyOperate::_compressImage()
{
    printf("--start_compressImage  ---\n");
    fflush(0);
    gParams.nExportStat = STAT_COMPRESS;
    if (gParams.nEffectImageCount > 0) {  //! 有有效图片（即有图片进行压缩，则删除原压缩包）
        QProcess process;
        process.start(gFlow.getCmd(QString("rm -f %1").arg(IMG_FILE)));
        process.waitForFinished();
#ifdef QUECTEL
        if(gFlow._zipWiter(IMG_FILE, IMG_DIR)){
#else
        process.start(gFlow.getCmd(QString("zip -rj %1 %2").arg(IMG_FILE).arg(IMG_DIR)));
        if (process.waitForFinished(300 * 1000)) {
#endif
            //! 图像压缩完毕后删除图像文件
            process.start(gFlow.getCmd(QString("rm -rf %1").arg(IMG_DIR)));
            process.waitForFinished();
            process.start(gFlow.getCmd(QString("mkdir -p %1").arg(IMG_DIR)));
            process.waitForFinished();
        }
    }
    gParams.nExportStat = STAT_COMPRESS_EXPORT;

    printf("-----_compressImage finished----\n");
    fflush(0);
}

/*!
 * \brief MyOperate::isBackgroundImage 判断当前图片是否为背景图（纯背景和物料点小于阈值的都视为背景图）
 * \param array
 * \return
 */
int MyOperate::_isBackgroundImage(char* array, int nSize, int pixelBias)
{
    int result = 0;
    for(int i=0; i<nSize; i+=(2*gParams.pixelDepth)){
        int r = array[i + 0 + pixelBias];
        int g = array[i + 1 + pixelBias];
        int b = array[i + 2 + pixelBias];
        int rgb = r+g+b;

        switch(gParams.nBGType){
        case BG_COLOR_BLUE:
            if(b <= gParams.nBGColorThreshold ||
                    b*255 <= rgb* gParams.nBGColorRatio){
                result ++;
            }
            break;
        case BG_COLOR_BLACK:
            if(rgb >= gParams.nBGColorThreshold){
                result ++;
            }
            break;
        case BG_COLOR_WHITE:
            if(rgb <= gParams.nBGColorThreshold ||
                    rgb >= gParams.nBGColorThreshold + gParams.nBGColorRatio){
                result ++;
            }
            break;
        case BG_COLOR_RED:
            if(r <= gParams.nBGColorThreshold ||
                    r*255 <= rgb*gParams.nBGColorRatio){
                result ++;
            }
            break;

        case BG_COLOR_GREEN:
            if(g <= gParams.nBGColorThreshold ||
                    g*255 <= rgb*gParams.nBGColorRatio){
                result ++;
            }
            break;
        }

        if(result >= gParams.nEffectMaterialPoint){
            break;
        }
    }

    return result;
}

#ifdef Q_OS_UNIX
/*!
 * \brief 获取绘图颜色
 * \param nIdx
 * \return
 */
Scalar MyOperate::_getColor(int nIdx)
{
    if (nIdx < m_vColor.size()) {
        return m_vColor[nIdx];
    }
    return Scalar(0, 0, 255);
}
#endif
