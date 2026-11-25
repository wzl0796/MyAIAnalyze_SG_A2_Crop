/****************************************************************************
** Meta object code from reading C++ file 'master.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.9.4)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../master.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#include <QtCore/QVector>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'master.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.9.4. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_Master_t {
    QByteArrayData data[16];
    char stringdata0[168];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_Master_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_Master_t qt_meta_stringdata_Master = {
    {
QT_MOC_LITERAL(0, 0, 6), // "Master"
QT_MOC_LITERAL(1, 7, 12), // "sigSaveLabel"
QT_MOC_LITERAL(2, 20, 0), // ""
QT_MOC_LITERAL(3, 21, 7), // "cv::Mat"
QT_MOC_LITERAL(4, 29, 5), // "image"
QT_MOC_LITERAL(5, 35, 21), // "QVector<struMaterial>"
QT_MOC_LITERAL(6, 57, 9), // "vMaterial"
QT_MOC_LITERAL(7, 67, 10), // "sigSaveRaw"
QT_MOC_LITERAL(8, 78, 4), // "nWid"
QT_MOC_LITERAL(9, 83, 4), // "nHei"
QT_MOC_LITERAL(10, 88, 7), // "checkBg"
QT_MOC_LITERAL(11, 96, 13), // "sigInitThread"
QT_MOC_LITERAL(12, 110, 13), // "sigStartImage"
QT_MOC_LITERAL(13, 124, 18), // "sltProcessFinished"
QT_MOC_LITERAL(14, 143, 9), // "nSaveFlag"
QT_MOC_LITERAL(15, 153, 14) // "sltStartFeeder"

    },
    "Master\0sigSaveLabel\0\0cv::Mat\0image\0"
    "QVector<struMaterial>\0vMaterial\0"
    "sigSaveRaw\0nWid\0nHei\0checkBg\0sigInitThread\0"
    "sigStartImage\0sltProcessFinished\0"
    "nSaveFlag\0sltStartFeeder"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_Master[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       6,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       4,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   44,    2, 0x06 /* Public */,
       7,    3,   49,    2, 0x06 /* Public */,
      11,    0,   56,    2, 0x06 /* Public */,
      12,    0,   57,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      13,    1,   58,    2, 0x0a /* Public */,
      15,    0,   61,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3, 0x80000000 | 5,    4,    6,
    QMetaType::Void, QMetaType::Int, QMetaType::Int, QMetaType::Bool,    8,    9,   10,
    QMetaType::Void,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void, QMetaType::Int,   14,
    QMetaType::Void,

       0        // eod
};

void Master::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        Master *_t = static_cast<Master *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->sigSaveLabel((*reinterpret_cast< cv::Mat(*)>(_a[1])),(*reinterpret_cast< QVector<struMaterial>(*)>(_a[2]))); break;
        case 1: _t->sigSaveRaw((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< bool(*)>(_a[3]))); break;
        case 2: _t->sigInitThread(); break;
        case 3: _t->sigStartImage(); break;
        case 4: _t->sltProcessFinished((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 5: _t->sltStartFeeder(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            typedef void (Master::*_t)(cv::Mat , QVector<struMaterial> );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Master::sigSaveLabel)) {
                *result = 0;
                return;
            }
        }
        {
            typedef void (Master::*_t)(int , int , bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Master::sigSaveRaw)) {
                *result = 1;
                return;
            }
        }
        {
            typedef void (Master::*_t)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Master::sigInitThread)) {
                *result = 2;
                return;
            }
        }
        {
            typedef void (Master::*_t)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Master::sigStartImage)) {
                *result = 3;
                return;
            }
        }
    }
}

const QMetaObject Master::staticMetaObject = {
    { &QObject::staticMetaObject, qt_meta_stringdata_Master.data,
      qt_meta_data_Master,  qt_static_metacall, nullptr, nullptr}
};


const QMetaObject *Master::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *Master::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_Master.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int Master::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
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
void Master::sigSaveLabel(cv::Mat _t1, QVector<struMaterial> _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void Master::sigSaveRaw(int _t1, int _t2, bool _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)), const_cast<void*>(reinterpret_cast<const void*>(&_t3)) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void Master::sigInitThread()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void Master::sigStartImage()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
