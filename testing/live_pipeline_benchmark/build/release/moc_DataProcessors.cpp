/****************************************************************************
** Meta object code from reading C++ file 'DataProcessors.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../../src/DataProcessors.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'DataProcessors.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_DataProcessors_t {
    QByteArrayData data[37];
    char stringdata0[449];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_DataProcessors_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_DataProcessors_t qt_meta_stringdata_DataProcessors = {
    {
QT_MOC_LITERAL(0, 0, 14), // "DataProcessors"
QT_MOC_LITERAL(1, 15, 22), // "ProcessedDataAvailable"
QT_MOC_LITERAL(2, 38, 0), // ""
QT_MOC_LITERAL(3, 39, 12), // "const float*"
QT_MOC_LITERAL(4, 52, 6), // "buffer"
QT_MOC_LITERAL(5, 59, 5), // "nSize"
QT_MOC_LITERAL(6, 65, 6), // "nFrame"
QT_MOC_LITERAL(7, 72, 7), // "scan_id"
QT_MOC_LITERAL(8, 80, 12), // "second_angle"
QT_MOC_LITERAL(9, 93, 14), // "ReferenceReady"
QT_MOC_LITERAL(10, 108, 18), // "FocusDataAvailable"
QT_MOC_LITERAL(11, 127, 6), // "float*"
QT_MOC_LITERAL(12, 134, 4), // "data"
QT_MOC_LITERAL(13, 139, 5), // "nsize"
QT_MOC_LITERAL(14, 145, 20), // "SurfaceDataAvailable"
QT_MOC_LITERAL(15, 166, 4), // "size"
QT_MOC_LITERAL(16, 171, 5), // "start"
QT_MOC_LITERAL(17, 177, 3), // "end"
QT_MOC_LITERAL(18, 181, 18), // "DepthInfoAvailable"
QT_MOC_LITERAL(19, 200, 18), // "PhaseDataAvailable"
QT_MOC_LITERAL(20, 219, 5), // "frame"
QT_MOC_LITERAL(21, 225, 22), // "GetReconstructionState"
QT_MOC_LITERAL(22, 248, 8), // "ClearAll"
QT_MOC_LITERAL(23, 257, 21), // "OnSourceDataAvailable"
QT_MOC_LITERAL(24, 279, 13), // "const qint16*"
QT_MOC_LITERAL(25, 293, 24), // "OnProcessedDataAvailable"
QT_MOC_LITERAL(26, 318, 7), // "SetMode"
QT_MOC_LITERAL(27, 326, 4), // "mode"
QT_MOC_LITERAL(28, 331, 24), // "SetDispersionCoefficient"
QT_MOC_LITERAL(29, 356, 5), // "value"
QT_MOC_LITERAL(30, 362, 11), // "SetDataInfo"
QT_MOC_LITERAL(31, 374, 4), // "info"
QT_MOC_LITERAL(32, 379, 16), // "OnReferenceReady"
QT_MOC_LITERAL(33, 396, 18), // "SetSpectralShaping"
QT_MOC_LITERAL(34, 415, 3), // "val"
QT_MOC_LITERAL(35, 419, 6), // "method"
QT_MOC_LITERAL(36, 426, 22) // "SetSingleFrameDataFlag"

    },
    "DataProcessors\0ProcessedDataAvailable\0"
    "\0const float*\0buffer\0nSize\0nFrame\0"
    "scan_id\0second_angle\0ReferenceReady\0"
    "FocusDataAvailable\0float*\0data\0nsize\0"
    "SurfaceDataAvailable\0size\0start\0end\0"
    "DepthInfoAvailable\0PhaseDataAvailable\0"
    "frame\0GetReconstructionState\0ClearAll\0"
    "OnSourceDataAvailable\0const qint16*\0"
    "OnProcessedDataAvailable\0SetMode\0mode\0"
    "SetDispersionCoefficient\0value\0"
    "SetDataInfo\0info\0OnReferenceReady\0"
    "SetSpectralShaping\0val\0method\0"
    "SetSingleFrameDataFlag"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_DataProcessors[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      16,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       6,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    5,   94,    2, 0x06 /* Public */,
       9,    0,  105,    2, 0x06 /* Public */,
      10,    2,  106,    2, 0x06 /* Public */,
      14,    4,  111,    2, 0x06 /* Public */,
      18,    2,  120,    2, 0x06 /* Public */,
      19,    3,  125,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      21,    0,  132,    2, 0x0a /* Public */,
      22,    0,  133,    2, 0x0a /* Public */,
      23,    4,  134,    2, 0x0a /* Public */,
      25,    4,  143,    2, 0x0a /* Public */,
      26,    1,  152,    2, 0x0a /* Public */,
      28,    1,  155,    2, 0x0a /* Public */,
      30,    1,  158,    2, 0x0a /* Public */,
      32,    0,  161,    2, 0x0a /* Public */,
      33,    2,  162,    2, 0x0a /* Public */,
      36,    0,  167,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3, QMetaType::Int, QMetaType::Int, QMetaType::LongLong, QMetaType::Bool,    4,    5,    6,    7,    8,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 11, QMetaType::Int,   12,   13,
    QMetaType::Void, 0x80000000 | 11, QMetaType::Int, QMetaType::Int, QMetaType::Int,   12,   15,   16,   17,
    QMetaType::Void, QMetaType::Double, QMetaType::Double,    2,    2,
    QMetaType::Void, 0x80000000 | 11, QMetaType::Int, QMetaType::Int,   12,   13,   20,

 // slots: parameters
    QMetaType::QVariantMap,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 24, QMetaType::Int, QMetaType::Int, QMetaType::LongLong,   12,    5,    6,    7,
    QMetaType::Void, 0x80000000 | 3, QMetaType::Int, QMetaType::Int, QMetaType::LongLong,    4,    5,    6,    7,
    QMetaType::Void, QMetaType::Int,   27,
    QMetaType::Void, QMetaType::Float,   29,
    QMetaType::Void, QMetaType::QVariantMap,   31,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool, QMetaType::Int,   34,   35,
    QMetaType::Void,

       0        // eod
};

void DataProcessors::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<DataProcessors *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->ProcessedDataAvailable((*reinterpret_cast< const float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< qlonglong(*)>(_a[4])),(*reinterpret_cast< bool(*)>(_a[5]))); break;
        case 1: _t->ReferenceReady(); break;
        case 2: _t->FocusDataAvailable((*reinterpret_cast< float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 3: _t->SurfaceDataAvailable((*reinterpret_cast< float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< int(*)>(_a[4]))); break;
        case 4: _t->DepthInfoAvailable((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2]))); break;
        case 5: _t->PhaseDataAvailable((*reinterpret_cast< float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3]))); break;
        case 6: { QVariantMap _r = _t->GetReconstructionState();
            if (_a[0]) *reinterpret_cast< QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 7: _t->ClearAll(); break;
        case 8: _t->OnSourceDataAvailable((*reinterpret_cast< const qint16*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< qlonglong(*)>(_a[4]))); break;
        case 9: _t->OnProcessedDataAvailable((*reinterpret_cast< const float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< qlonglong(*)>(_a[4]))); break;
        case 10: _t->SetMode((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 11: _t->SetDispersionCoefficient((*reinterpret_cast< float(*)>(_a[1]))); break;
        case 12: _t->SetDataInfo((*reinterpret_cast< const QVariantMap(*)>(_a[1]))); break;
        case 13: _t->OnReferenceReady(); break;
        case 14: _t->SetSpectralShaping((*reinterpret_cast< bool(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 15: _t->SetSingleFrameDataFlag(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (DataProcessors::*)(const float * , int , int , qlonglong , bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessors::ProcessedDataAvailable)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (DataProcessors::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessors::ReferenceReady)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (DataProcessors::*)(float * , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessors::FocusDataAvailable)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (DataProcessors::*)(float * , int , int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessors::SurfaceDataAvailable)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (DataProcessors::*)(double , double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessors::DepthInfoAvailable)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (DataProcessors::*)(float * , int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessors::PhaseDataAvailable)) {
                *result = 5;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject DataProcessors::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_DataProcessors.data,
    qt_meta_data_DataProcessors,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *DataProcessors::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DataProcessors::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_DataProcessors.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int DataProcessors::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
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
void DataProcessors::ProcessedDataAvailable(const float * _t1, int _t2, int _t3, qlonglong _t4, bool _t5)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t5))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void DataProcessors::ReferenceReady()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void DataProcessors::FocusDataAvailable(float * _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void DataProcessors::SurfaceDataAvailable(float * _t1, int _t2, int _t3, int _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void DataProcessors::DepthInfoAvailable(double _t1, double _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void DataProcessors::PhaseDataAvailable(float * _t1, int _t2, int _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
