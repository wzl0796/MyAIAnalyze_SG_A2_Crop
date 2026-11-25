#ifndef MYUSBTHREAD_H
#define MYUSBTHREAD_H

#include "libs/libusb/include/libusb.h"
#include <sys/time.h>
#include <QObject>
#include <QThread>
#include <thread>
#include "myparams.h"
#include "myflow.h"

#define USB_MAX_READ_SIZE PKT_UPGRADE_LEN
//#define USB_MAX_READ_SIZE 49184
#define USB_MAX_COMMAND_SIZE (PKT_CMD_LEN)
#define USB_RW_TIMEOUT 5000

#define READ_TRANSFER_NUM 100

#define USB_CPU_MASK 40

/*!
 * \enum 枚举Data类型
 */
enum {
    DATATYPE_IMG = 0,
    DATATYPE_COMMAND,
    DATATYPE_BAD
};

#define USB_BAIS 8 // USB 信息起始位置偏置，前2个字节用来存储指令类型

typedef unsigned char uchar;
typedef unsigned int uint;

#define USB_DEVICE_NUM 1
const uint USB_VIDS[] = {0x04b4};
const uint USB_PIDS[] = {0x00f1};


enum {
    RW_CORRECT = 0,
    ERR_READ_SIZE,
    ERR_READ_DISCONTINUEOUS,
    ERR_READ_DATA,
    ERR_READ_FIRSTROW,
    ERR_WRITE_SIZE
};

enum {
    USB_DEVICE_CONNECTED = 0,
    USB_DEVICE_DETACHED,
    USB_DEVICE_ATTACHED
};

struct usbDevice
{
	libusb_device_handle* handle;
	uint8_t endpoint_in;
	uint8_t endpoint_out;
	uint8_t bus;
	uint8_t addr;
	int nb_ifaces;
};


/*
    Author: 朱贤朋
    Date: 2022-11-28
    Method: 对经过抠图和RLE压缩后的数据进行恢复
    Parameters:
        src: 压缩数据指针
        target: 二维数组[img_nums][img_width * 3 * pack_rows / img_nums]，记录不同图片的解码结果
        pack_rows: 当前需要解压数据中包含数据总行数
        img_nums: 当前需要解压数据中包含的图片数量
        img_width: 解压图片的宽度
        flag: 0-传输时不补0， 1-传输时会每行补0至8的整数倍
    Note: 本函数解析数据时像素值RGB（BGR）完全按照传输时的数据顺序
*/
void praseData(const char* src,
                char ** const target,
                const int pack_rows,
                const int img_nums,
                const int img_width,
                const int flag
                );


class MyUsbThread : public QThread {
    Q_OBJECT
public:
    explicit MyUsbThread(uint vid, uint pid);
    ~MyUsbThread();

    inline void stop(){m_bRunning = false;}
    inline bool isRunning() {return m_bRunning;}
    void handleAnycTransfer();

signals:
    void sigUsbImgDataReceived(int nIdx, uint nRow);
    void sigUsbCommandReceived(uchar*, int);
    void sigUsbBadDataReceived(int nIdx, uint nRow);

public slots:
    void sltSendUsbData(char*, int); // 槽：通过USB发送数据 
    void setPackLen(int nSize);
    void clearStatistics(void);      // 清空统计数据

protected:
    void run(void);

private:
    void usbInit();
    int getTargetUsbDevice();
    int usbOpen(libusb_device *pDevice);
    int usbClose();
    int usbWriteSync(uchar* pData, int nSize);
    int usbReadSync();
    // void runListen(); // 热插拔事件监听
    void runReadData(); // 读取下位机数据
    uint ReadData();
    void _analyzeData(uchar *);             /*! 处理图像数据(128*384) */
    void _analyzeData_256(uchar *);         /*! 处理图像数据(256*768) */
    void calcLossAndRepair(int, int row);
    // void runWriteData(); // 向下位机发送数据
    uint _getRowNum(uchar *p);  /*! 获取行号 */
    uint _getDataType(uchar *p, int readsize); // 获取数据类型
    void sendStartSignal(usbDevice *dev);

private:
    uint m_nUsbVid;
    uint m_nUsbPid;
    usbDevice m_usbDevice;
    bool m_bRunning = false;
    int m_nUsbAttachStatus;
    // int m_model = 0; // 0-读模式 1-写模式

    uchar* m_pReadBuffer;
    int m_ReadDataSize;
    // uchar* m_pWriteBuffer;
    uchar* m_pCommandBuffer;

    uint m_nLastRowNum;
    uint m_nTimeOutCount;
    uint buf_idx;

    uint m_nPackDataLen;

    uint m_nPackDataLenBad;
    uint buf_idx_bd;

    /** 通信统计 */
    bool m_bFirst[MAX_CAM];
    uint m_nCorrect[MAX_CAM];   //! 正确行号
    int m_nRcv[MAX_CAM];
    int m_nMiss[MAX_CAM];

    // for aync transfer
    struct libusb_transfer* m_readTransfers[READ_TRANSFER_NUM];
    unsigned char* m_pReadTransferBuf[READ_TRANSFER_NUM];
};

#endif
