/****************************************************************************
** Meta object code from reading C++ file 'myusbthread.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.9.4)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../myusbthread.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'myusbthread.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.9.4. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_MyUsbThread_t {
    QByteArrayData data[13];
    char stringdata0[150];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MyUsbThread_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MyUsbThread_t qt_meta_stringdata_MyUsbThread = {
    {
QT_MOC_LITERAL(0, 0, 11), // "MyUsbThread"
QT_MOC_LITERAL(1, 12, 21), // "sigUsbImgDataReceived"
QT_MOC_LITERAL(2, 34, 0), // ""
QT_MOC_LITERAL(3, 35, 4), // "nIdx"
QT_MOC_LITERAL(4, 40, 4), // "nRow"
QT_MOC_LITERAL(5, 45, 21), // "sigUsbCommandReceived"
QT_MOC_LITERAL(6, 67, 6), // "uchar*"
QT_MOC_LITERAL(7, 74, 21), // "sigUsbBadDataReceived"
QT_MOC_LITERAL(8, 96, 14), // "sltSendUsbData"
QT_MOC_LITERAL(9, 111, 5), // "char*"
QT_MOC_LITERAL(10, 117, 10), // "setPackLen"
QT_MOC_LITERAL(11, 128, 5), // "nSize"
QT_MOC_LITERAL(12, 134, 15) // "clearStatistics"

    },
    "MyUsbThread\0sigUsbImgDataReceived\0\0"
    "nIdx\0nRow\0sigUsbCommandReceived\0uchar*\0"
    "sigUsbBadDataReceived\0sltSendUsbData\0"
    "char*\0setPackLen\0nSize\0clearStatistics"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MyUsbThread[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       6,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   44,    2, 0x06 /* Public */,
       5,    2,   49,    2, 0x06 /* Public */,
       7,    2,   54,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       8,    2,   59,    2, 0x0a /* Public */,
      10,    1,   64,    2, 0x0a /* Public */,
      12,    0,   67,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int, QMetaType::UInt,    3,    4,
    QMetaType::Void, 0x80000000 | 6, QMetaType::Int,    2,    2,
    QMetaType::Void, QMetaType::Int, QMetaType::UInt,    3,    4,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 9, QMetaType::Int,    2,    2,
    QMetaType::Void, QMetaType::Int,   11,
    QMetaType::Void,

       0        // eod
};

void MyUsbThread::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        MyUsbThread *_t = static_cast<MyUsbThread *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->sigUsbImgDataReceived((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< uint(*)>(_a[2]))); break;
        case 1: _t->sigUsbCommandReceived((*reinterpret_cast< uchar*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 2: _t->sigUsbBadDataReceived((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< uint(*)>(_a[2]))); break;
        case 3: _t->sltSendUsbData((*reinterpret_cast< char*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 4: _t->setPackLen((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 5: _t->clearStatistics(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            typedef void (MyUsbThread::*_t)(int , uint );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyUsbThread::sigUsbImgDataReceived)) {
                *result = 0;
                return;
            }
        }
        {
            typedef void (MyUsbThread::*_t)(uchar * , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyUsbThread::sigUsbCommandReceived)) {
                *result = 1;
                return;
            }
        }
        {
            typedef void (MyUsbThread::*_t)(int , uint );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyUsbThread::sigUsbBadDataReceived)) {
                *result = 2;
                return;
            }
        }
    }
}

const QMetaObject MyUsbThread::staticMetaObject = {
    { &QThread::staticMetaObject, qt_meta_stringdata_MyUsbThread.data,
      qt_meta_data_MyUsbThread,  qt_static_metacall, nullptr, nullptr}
};


const QMetaObject *MyUsbThread::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MyUsbThread::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MyUsbThread.stringdata0))
        return static_cast<void*>(this);
    return QThread::qt_metacast(_clname);
}

int MyUsbThread::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QThread::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 6)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 6;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 6)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 6;
    }
    return _id;
}

// SIGNAL 0
void MyUsbThread::sigUsbImgDataReceived(int _t1, uint _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void MyUsbThread::sigUsbCommandReceived(uchar * _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void MyUsbThread::sigUsbBadDataReceived(int _t1, uint _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
