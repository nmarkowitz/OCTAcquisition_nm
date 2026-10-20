/****************************************************************************
** Meta object code from reading C++ file 'DataSource.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../../src/DataSource.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'DataSource.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_DataSource_t {
    QByteArrayData data[35];
    char stringdata0[347];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_DataSource_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_DataSource_t qt_meta_stringdata_DataSource = {
    {
QT_MOC_LITERAL(0, 0, 10), // "DataSource"
QT_MOC_LITERAL(1, 11, 13), // "DataAvailable"
QT_MOC_LITERAL(2, 25, 0), // ""
QT_MOC_LITERAL(3, 26, 13), // "const qint16*"
QT_MOC_LITERAL(4, 40, 4), // "data"
QT_MOC_LITERAL(5, 45, 5), // "nsize"
QT_MOC_LITERAL(6, 51, 12), // "frame_number"
QT_MOC_LITERAL(7, 64, 7), // "scan_id"
QT_MOC_LITERAL(8, 72, 7), // "Started"
QT_MOC_LITERAL(9, 80, 7), // "Stopped"
QT_MOC_LITERAL(10, 88, 5), // "Error"
QT_MOC_LITERAL(11, 94, 3), // "msg"
QT_MOC_LITERAL(12, 98, 5), // "level"
QT_MOC_LITERAL(13, 104, 4), // "Scan"
QT_MOC_LITERAL(14, 109, 9), // "nScanMode"
QT_MOC_LITERAL(15, 119, 4), // "Stop"
QT_MOC_LITERAL(16, 124, 11), // "SetScanInfo"
QT_MOC_LITERAL(17, 136, 4), // "info"
QT_MOC_LITERAL(18, 141, 14), // "SetProcessMode"
QT_MOC_LITERAL(19, 156, 1), // "n"
QT_MOC_LITERAL(20, 158, 10), // "SetSource0"
QT_MOC_LITERAL(21, 169, 7), // "bActive"
QT_MOC_LITERAL(22, 177, 10), // "SetSource1"
QT_MOC_LITERAL(23, 188, 8), // "SetScanY"
QT_MOC_LITERAL(24, 197, 1), // "b"
QT_MOC_LITERAL(25, 199, 18), // "SetExternalTrigger"
QT_MOC_LITERAL(26, 218, 9), // "bExternal"
QT_MOC_LITERAL(27, 228, 25), // "SetExternalTriggerEnabled"
QT_MOC_LITERAL(28, 254, 7), // "enabled"
QT_MOC_LITERAL(29, 262, 21), // "SetOutputCombinedOnly"
QT_MOC_LITERAL(30, 284, 5), // "bOnly"
QT_MOC_LITERAL(31, 290, 12), // "SetRecording"
QT_MOC_LITERAL(32, 303, 18), // "SetIgnoreOverwrite"
QT_MOC_LITERAL(33, 322, 20), // "PostRecordingCleanUp"
QT_MOC_LITERAL(34, 343, 3) // "Run"

    },
    "DataSource\0DataAvailable\0\0const qint16*\0"
    "data\0nsize\0frame_number\0scan_id\0Started\0"
    "Stopped\0Error\0msg\0level\0Scan\0nScanMode\0"
    "Stop\0SetScanInfo\0info\0SetProcessMode\0"
    "n\0SetSource0\0bActive\0SetSource1\0"
    "SetScanY\0b\0SetExternalTrigger\0bExternal\0"
    "SetExternalTriggerEnabled\0enabled\0"
    "SetOutputCombinedOnly\0bOnly\0SetRecording\0"
    "SetIgnoreOverwrite\0PostRecordingCleanUp\0"
    "Run"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_DataSource[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      20,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       6,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    4,  114,    2, 0x06 /* Public */,
       1,    3,  123,    2, 0x26 /* Public | MethodCloned */,
       8,    0,  130,    2, 0x06 /* Public */,
       9,    0,  131,    2, 0x06 /* Public */,
      10,    2,  132,    2, 0x06 /* Public */,
      10,    1,  137,    2, 0x26 /* Public | MethodCloned */,

 // slots: name, argc, parameters, tag, flags
      13,    1,  140,    2, 0x0a /* Public */,
      15,    0,  143,    2, 0x0a /* Public */,
      16,    1,  144,    2, 0x0a /* Public */,
      18,    1,  147,    2, 0x0a /* Public */,
      20,    1,  150,    2, 0x0a /* Public */,
      22,    1,  153,    2, 0x0a /* Public */,
      23,    1,  156,    2, 0x0a /* Public */,
      25,    1,  159,    2, 0x0a /* Public */,
      27,    1,  162,    2, 0x0a /* Public */,
      29,    1,  165,    2, 0x0a /* Public */,
      31,    1,  168,    2, 0x0a /* Public */,
      32,    1,  171,    2, 0x0a /* Public */,
      33,    0,  174,    2, 0x0a /* Public */,
      34,    0,  175,    2, 0x09 /* Protected */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3, QMetaType::Int, QMetaType::Int, QMetaType::LongLong,    4,    5,    6,    7,
    QMetaType::Void, 0x80000000 | 3, QMetaType::Int, QMetaType::Int,    4,    5,    6,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString, QMetaType::Int,   11,   12,
    QMetaType::Void, QMetaType::QString,   11,

 // slots: parameters
    QMetaType::LongLong, QMetaType::Int,   14,
    QMetaType::Void,
    QMetaType::Bool, QMetaType::QVariantMap,   17,
    QMetaType::Void, QMetaType::Int,   19,
    QMetaType::Void, QMetaType::Bool,   21,
    QMetaType::Void, QMetaType::Bool,   21,
    QMetaType::Void, QMetaType::Bool,   24,
    QMetaType::Void, QMetaType::Bool,   26,
    QMetaType::Void, QMetaType::Bool,   28,
    QMetaType::Void, QMetaType::Bool,   30,
    QMetaType::Void, QMetaType::Bool,   24,
    QMetaType::Void, QMetaType::Bool,   24,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void DataSource::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<DataSource *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->DataAvailable((*reinterpret_cast< const qint16*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< qlonglong(*)>(_a[4]))); break;
        case 1: _t->DataAvailable((*reinterpret_cast< const qint16*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3]))); break;
        case 2: _t->Started(); break;
        case 3: _t->Stopped(); break;
        case 4: _t->Error((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 5: _t->Error((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 6: { qlonglong _r = _t->Scan((*reinterpret_cast< int(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< qlonglong*>(_a[0]) = std::move(_r); }  break;
        case 7: _t->Stop(); break;
        case 8: { bool _r = _t->SetScanInfo((*reinterpret_cast< const QVariantMap(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 9: _t->SetProcessMode((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 10: _t->SetSource0((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 11: _t->SetSource1((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 12: _t->SetScanY((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 13: _t->SetExternalTrigger((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 14: _t->SetExternalTriggerEnabled((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 15: _t->SetOutputCombinedOnly((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 16: _t->SetRecording((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 17: _t->SetIgnoreOverwrite((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 18: _t->PostRecordingCleanUp(); break;
        case 19: _t->Run(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (DataSource::*)(const qint16 * , int , int , qlonglong );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataSource::DataAvailable)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (DataSource::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataSource::Started)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (DataSource::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataSource::Stopped)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (DataSource::*)(const QString & , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataSource::Error)) {
                *result = 4;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject DataSource::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_DataSource.data,
    qt_meta_data_DataSource,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *DataSource::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DataSource::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_DataSource.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int DataSource::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 20)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 20;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 20)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 20;
    }
    return _id;
}

// SIGNAL 0
void DataSource::DataAvailable(const qint16 * _t1, int _t2, int _t3, qlonglong _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 2
void DataSource::Started()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void DataSource::Stopped()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void DataSource::Error(const QString & _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
