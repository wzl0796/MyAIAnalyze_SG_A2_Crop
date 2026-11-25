/****************************************************************************
** Meta object code from reading C++ file 'myprocess.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.9.4)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../myprocess.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'myprocess.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.9.4. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_MyProcess_t {
    QByteArrayData data[15];
    char stringdata0[177];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MyProcess_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MyProcess_t qt_meta_stringdata_MyProcess = {
    {
QT_MOC_LITERAL(0, 0, 9), // "MyProcess"
QT_MOC_LITERAL(1, 10, 18), // "sigProcessFinished"
QT_MOC_LITERAL(2, 29, 0), // ""
QT_MOC_LITERAL(3, 30, 14), // "sigSendUsbData"
QT_MOC_LITERAL(4, 45, 5), // "char*"
QT_MOC_LITERAL(5, 51, 15), // "sltStartProcess"
QT_MOC_LITERAL(6, 67, 4), // "nRow"
QT_MOC_LITERAL(7, 72, 13), // "sltInitSocket"
QT_MOC_LITERAL(8, 86, 14), // "sltResetPxOfEj"
QT_MOC_LITERAL(9, 101, 13), // "sltResetModel"
QT_MOC_LITERAL(10, 115, 5), // "index"
QT_MOC_LITERAL(11, 121, 11), // "sltDelModel"
QT_MOC_LITERAL(12, 133, 17), // "sltResetThreshold"
QT_MOC_LITERAL(13, 151, 13), // "sltStartImage"
QT_MOC_LITERAL(14, 165, 11) // "sltSimulate"

    },
    "MyProcess\0sigProcessFinished\0\0"
    "sigSendUsbData\0char*\0sltStartProcess\0"
    "nRow\0sltInitSocket\0sltResetPxOfEj\0"
    "sltResetModel\0index\0sltDelModel\0"
    "sltResetThreshold\0sltStartImage\0"
    "sltSimulate"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MyProcess[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
      10,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       2,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   64,    2, 0x06 /* Public */,
       3,    2,   67,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       5,    1,   72,    2, 0x0a /* Public */,
       7,    0,   75,    2, 0x0a /* Public */,
       8,    0,   76,    2, 0x0a /* Public */,
       9,    1,   77,    2, 0x0a /* Public */,
      11,    1,   80,    2, 0x0a /* Public */,
      12,    0,   83,    2, 0x0a /* Public */,
      13,    0,   84,    2, 0x0a /* Public */,
      14,    0,   85,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int,    2,
    QMetaType::Void, 0x80000000 | 4, QMetaType::Int,    2,    2,

 // slots: parameters
    QMetaType::Void, QMetaType::Int,    6,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Short,   10,
    QMetaType::Void, QMetaType::Short,   10,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void MyProcess::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        MyProcess *_t = static_cast<MyProcess *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->sigProcessFinished((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 1: _t->sigSendUsbData((*reinterpret_cast< char*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 2: _t->sltStartProcess((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 3: _t->sltInitSocket(); break;
        case 4: _t->sltResetPxOfEj(); break;
        case 5: _t->sltResetModel((*reinterpret_cast< short(*)>(_a[1]))); break;
        case 6: _t->sltDelModel((*reinterpret_cast< short(*)>(_a[1]))); break;
        case 7: _t->sltResetThreshold(); break;
        case 8: _t->sltStartImage(); break;
        case 9: _t->sltSimulate(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            typedef void (MyProcess::*_t)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyProcess::sigProcessFinished)) {
                *result = 0;
                return;
            }
        }
        {
            typedef void (MyProcess::*_t)(char * , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyProcess::sigSendUsbData)) {
                *result = 1;
                return;
            }
        }
    }
}

const QMetaObject MyProcess::staticMetaObject = {
    { &QObject::staticMetaObject, qt_meta_stringdata_MyProcess.data,
      qt_meta_data_MyProcess,  qt_static_metacall, nullptr, nullptr}
};


const QMetaObject *MyProcess::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MyProcess::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MyProcess.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int MyProcess::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 10)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 10;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 10)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 10;
    }
    return _id;
}

// SIGNAL 0
void MyProcess::sigProcessFinished(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void MyProcess::sigSendUsbData(char * _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
