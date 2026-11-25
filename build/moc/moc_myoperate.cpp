/****************************************************************************
** Meta object code from reading C++ file 'myoperate.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.9.4)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../myoperate.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#include <QtCore/QVector>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'myoperate.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.9.4. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_MyOperate_t {
    QByteArrayData data[18];
    char stringdata0[185];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MyOperate_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MyOperate_t qt_meta_stringdata_MyOperate = {
    {
QT_MOC_LITERAL(0, 0, 9), // "MyOperate"
QT_MOC_LITERAL(1, 10, 19), // "sigOpModelUpgradeOk"
QT_MOC_LITERAL(2, 30, 0), // ""
QT_MOC_LITERAL(3, 31, 13), // "sigOpLookupOK"
QT_MOC_LITERAL(4, 45, 14), // "sltInitProcess"
QT_MOC_LITERAL(5, 60, 10), // "sltSaveRaw"
QT_MOC_LITERAL(6, 71, 4), // "nWid"
QT_MOC_LITERAL(7, 76, 4), // "nHei"
QT_MOC_LITERAL(8, 81, 7), // "checkBg"
QT_MOC_LITERAL(9, 89, 12), // "sltSaveLabel"
QT_MOC_LITERAL(10, 102, 7), // "cv::Mat"
QT_MOC_LITERAL(11, 110, 3), // "img"
QT_MOC_LITERAL(12, 114, 21), // "QVector<struMaterial>"
QT_MOC_LITERAL(13, 136, 4), // "vMat"
QT_MOC_LITERAL(14, 141, 14), // "sltExecOperate"
QT_MOC_LITERAL(15, 156, 5), // "nType"
QT_MOC_LITERAL(16, 162, 16), // "sltShellFinished"
QT_MOC_LITERAL(17, 179, 5) // "nExit"

    },
    "MyOperate\0sigOpModelUpgradeOk\0\0"
    "sigOpLookupOK\0sltInitProcess\0sltSaveRaw\0"
    "nWid\0nHei\0checkBg\0sltSaveLabel\0cv::Mat\0"
    "img\0QVector<struMaterial>\0vMat\0"
    "sltExecOperate\0nType\0sltShellFinished\0"
    "nExit"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MyOperate[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       7,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       2,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   49,    2, 0x06 /* Public */,
       3,    0,   52,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       4,    0,   53,    2, 0x0a /* Public */,
       5,    3,   54,    2, 0x0a /* Public */,
       9,    2,   61,    2, 0x0a /* Public */,
      14,    1,   66,    2, 0x0a /* Public */,
      16,    1,   69,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Short,    2,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int, QMetaType::Int, QMetaType::Bool,    6,    7,    8,
    QMetaType::Void, 0x80000000 | 10, 0x80000000 | 12,   11,   13,
    QMetaType::Void, QMetaType::Int,   15,
    QMetaType::Void, QMetaType::Int,   17,

       0        // eod
};

void MyOperate::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        MyOperate *_t = static_cast<MyOperate *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->sigOpModelUpgradeOk((*reinterpret_cast< short(*)>(_a[1]))); break;
        case 1: _t->sigOpLookupOK(); break;
        case 2: _t->sltInitProcess(); break;
        case 3: _t->sltSaveRaw((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< bool(*)>(_a[3]))); break;
        case 4: _t->sltSaveLabel((*reinterpret_cast< cv::Mat(*)>(_a[1])),(*reinterpret_cast< QVector<struMaterial>(*)>(_a[2]))); break;
        case 5: _t->sltExecOperate((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 6: _t->sltShellFinished((*reinterpret_cast< int(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            typedef void (MyOperate::*_t)(short );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyOperate::sigOpModelUpgradeOk)) {
                *result = 0;
                return;
            }
        }
        {
            typedef void (MyOperate::*_t)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MyOperate::sigOpLookupOK)) {
                *result = 1;
                return;
            }
        }
    }
}

const QMetaObject MyOperate::staticMetaObject = {
    { &QObject::staticMetaObject, qt_meta_stringdata_MyOperate.data,
      qt_meta_data_MyOperate,  qt_static_metacall, nullptr, nullptr}
};


const QMetaObject *MyOperate::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MyOperate::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MyOperate.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int MyOperate::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 7)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 7;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 7)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 7;
    }
    return _id;
}

// SIGNAL 0
void MyOperate::sigOpModelUpgradeOk(short _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void MyOperate::sigOpLookupOK()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
