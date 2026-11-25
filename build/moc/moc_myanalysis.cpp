/****************************************************************************
** Meta object code from reading C++ file 'myanalysis.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.9.4)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../myanalysis.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'myanalysis.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.9.4. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_MyAnalysis_t {
    QByteArrayData data[20];
    char stringdata0[268];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MyAnalysis_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MyAnalysis_t qt_meta_stringdata_MyAnalysis = {
    {
QT_MOC_LITERAL(0, 0, 10), // "MyAnalysis"
QT_MOC_LITERAL(1, 11, 14), // "sigStartFeeder"
QT_MOC_LITERAL(2, 26, 0), // ""
QT_MOC_LITERAL(3, 27, 15), // "sigResetChannel"
QT_MOC_LITERAL(4, 43, 14), // "sigExecOperate"
QT_MOC_LITERAL(5, 58, 12), // "sigModelMode"
QT_MOC_LITERAL(6, 71, 11), // "sigDelModel"
QT_MOC_LITERAL(7, 83, 17), // "sigResetThreshold"
QT_MOC_LITERAL(8, 101, 14), // "sigSendUsbData"
QT_MOC_LITERAL(9, 116, 5), // "char*"
QT_MOC_LITERAL(10, 122, 13), // "sigSetPackLen"
QT_MOC_LITERAL(11, 136, 21), // "sigSetThreadRunStatus"
QT_MOC_LITERAL(12, 158, 19), // "sigResetThreadQueue"
QT_MOC_LITERAL(13, 178, 15), // "sigClearUDPData"
QT_MOC_LITERAL(14, 194, 11), // "sigSimulate"
QT_MOC_LITERAL(15, 206, 13), // "sltInitSocket"
QT_MOC_LITERAL(16, 220, 11), // "sltReadData"
QT_MOC_LITERAL(17, 232, 11), // "sltLookupOk"
QT_MOC_LITERAL(18, 244, 16), // "sltReciveCommand"
QT_MOC_LITERAL(19, 261, 6) // "uchar*"

    },
    "MyAnalysis\0sigStartFeeder\0\0sigResetChannel\0"
    "sigExecOperate\0sigModelMode\0sigDelModel\0"
    "sigResetThreshold\0sigSendUsbData\0char*\0"
    "sigSetPackLen\0sigSetThreadRunStatus\0"
    "sigResetThreadQueue\0sigClearUDPData\0"
    "sigSimulate\0sltInitSocket\0sltReadData\0"
    "sltLookupOk\0sltReciveCommand\0uchar*"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MyAnalysis[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
      16,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
      12,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   94,    2, 0x06 /* Public */,
       3,    0,   95,    2, 0x06 /* Public */,
       4,    1,   96,    2, 0x06 /* Public */,
       5,    1,   99,    2, 0x06 /* Public */,
       6,    1,  102,    2, 0x06 /* Public */,
       7,    0,  105,    2, 0x06 /* Public */,
       8,    2,  106,    2, 0x06 /* Public */,
      10,    1,  111,    2, 0x06 /* Public */,
      11,    1,  114,    2, 0x06 /* Public */,
      12,    0,  117,    2, 0x06 /* Public */,
      13,    0,  118,    2, 0x06 /* Public */,
      14,    0,  119,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      15,    0,  120,    2, 0x0a /* Public */,
      16,    0,  121,    2, 0x0a /* Public */,
      17,    0,  122,    2, 0x0a /* Public */,
      18,    2,  123,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,    2,
    QMetaType::Void, QMetaType::Short,    2,
    QMetaType::Void, QMetaType::Short,    2,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 9, QMetaType::Int,    2,    2,
    QMetaType::Void, QMetaType::Int,    2,
    QMetaType::Void, QMetaType::Bool,    2,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 19, QMetaType::Int,    2,    2,

       0        // eod
};

void MyAnalysis::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        MyAnalysis *_t = static_cast<MyAnalysis *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->sigStartFeeder(); break;
        case 1: _t->sigResetChannel(); break;
        case 2: _t->sigExecOperate((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 3: _t->sigModelMode((*reinterpret_cast< short(*)>(_a[1]))); break;
        case 4: _t->sigDelModel((*reinterpret_cast< short(*)>(_a[1]))); break;
        case 5: _t->sigResetThreshold(); break;
        case 6: _t->sigSendUsbData((*reinterpret_cast< char*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 7: _t->sigSetPackLen((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 8: _t->sigSetThreadRunStatus((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 9: _t->sigResetThreadQueue(); break;
        case 10: _t->sigClearUDPData(); break;
        case 11: _t->sigSimulate(); break;
        case 12: _t->sltInitSocket(); break;
        case 13: _t->sltReadData(); break;
        case 14: _t->sltLookupOk(); break;
        case 15: _t->sltReciveCommand((*reinterpret_cast< uchar*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            typedef void (MyAnalysis::*_t)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyAnalysis::sigStartFeeder)) {
                *result = 0;
                return;
            }
        }
        {
            typedef void (MyAnalysis::*_t)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyAnalysis::sigResetChannel)) {
                *result = 1;
                return;
            }
        }
        {
            typedef void (MyAnalysis::*_t)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyAnalysis::sigExecOperate)) {
                *result = 2;
                return;
            }
        }
        {
            typedef void (MyAnalysis::*_t)(short );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyAnalysis::sigModelMode)) {
                *result = 3;
                return;
            }
        }
        {
            typedef void (MyAnalysis::*_t)(short );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyAnalysis::sigDelModel)) {
                *result = 4;
                return;
            }
        }
        {
            typedef void (MyAnalysis::*_t)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyAnalysis::sigResetThreshold)) {
                *result = 5;
                return;
            }
        }
        {
            typedef void (MyAnalysis::*_t)(char * , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyAnalysis::sigSendUsbData)) {
                *result = 6;
                return;
            }
        }
        {
            typedef void (MyAnalysis::*_t)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyAnalysis::sigSetPackLen)) {
                *result = 7;
                return;
            }
        }
        {
            typedef void (MyAnalysis::*_t)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyAnalysis::sigSetThreadRunStatus)) {
                *result = 8;
                return;
            }
        }
        {
            typedef void (MyAnalysis::*_t)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyAnalysis::sigResetThreadQueue)) {
                *result = 9;
                return;
            }
        }
        {
            typedef void (MyAnalysis::*_t)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyAnalysis::sigClearUDPData)) {
                *result = 10;
                return;
            }
        }
        {
            typedef void (MyAnalysis::*_t)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyAnalysis::sigSimulate)) {
                *result = 11;
                return;
            }
        }
    }
}

const QMetaObject MyAnalysis::staticMetaObject = {
    { &QObject::staticMetaObject, qt_meta_stringdata_MyAnalysis.data,
      qt_meta_data_MyAnalysis,  qt_static_metacall, nullptr, nullptr}
};


const QMetaObject *MyAnalysis::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MyAnalysis::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MyAnalysis.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int MyAnalysis::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 16)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 16;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 16)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 16;
    }
    return _id;
}

// SIGNAL 0
void MyAnalysis::sigStartFeeder()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void MyAnalysis::sigResetChannel()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void MyAnalysis::sigExecOperate(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void MyAnalysis::sigModelMode(short _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void MyAnalysis::sigDelModel(short _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void MyAnalysis::sigResetThreshold()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void MyAnalysis::sigSendUsbData(char * _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 6, _a);
}

// SIGNAL 7
void MyAnalysis::sigSetPackLen(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 7, _a);
}

// SIGNAL 8
void MyAnalysis::sigSetThreadRunStatus(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 8, _a);
}

// SIGNAL 9
void MyAnalysis::sigResetThreadQueue()
{
    QMetaObject::activate(this, &staticMetaObject, 9, nullptr);
}

// SIGNAL 10
void MyAnalysis::sigClearUDPData()
{
    QMetaObject::activate(this, &staticMetaObject, 10, nullptr);
}

// SIGNAL 11
void MyAnalysis::sigSimulate()
{
    QMetaObject::activate(this, &staticMetaObject, 11, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
