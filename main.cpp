#include <QCoreApplication>
#include "master.h"
#include <QTextCodec>
#include "sched.h"
#include "ai_quectel/Quectel.h"
int main(int argc, char *argv[])
{
//    cpu_set_t mask;
//    CPU_ZERO(&mask);
//    CPU_SET(6, &mask);
//    sched_setaffinity(0, sizeof(cpu_set_t), &mask);

//    int prio = 99;
//    sched_setscheduler(0, SCHED_FIFO, (struct sched_param*) &prio);

    Quectel::onCreate();

    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));
    QCoreApplication a(argc, argv);

    bool bTestPic = false;
    if(2 == argc && QString(argv[1]) == "test")
        bTestPic = true;

    Master master(bTestPic);
    Q_UNUSED(master);
    return a.exec();
}
