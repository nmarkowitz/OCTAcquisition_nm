/****************************************************************************
** Meta object code from reading C++ file 'DataProcessor.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../../src/DataProcessor.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'DataProcessor.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_DataProcessor_t {
    QByteArrayData data[43];
    char stringdata0[470];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_DataProcessor_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_DataProcessor_t qt_meta_stringdata_DataProcessor = {
    {
QT_MOC_LITERAL(0, 0, 13), // "DataProcessor"
QT_MOC_LITERAL(1, 14, 14), // "ReferenceReady"
QT_MOC_LITERAL(2, 29, 0), // ""
QT_MOC_LITERAL(3, 30, 13), // "DataAvailable"
QT_MOC_LITERAL(4, 44, 12), // "const float*"
QT_MOC_LITERAL(5, 57, 6), // "buffer"
QT_MOC_LITERAL(6, 64, 5), // "nSize"
QT_MOC_LITERAL(7, 70, 6), // "nFrame"
QT_MOC_LITERAL(8, 77, 7), // "nScanId"
QT_MOC_LITERAL(9, 85, 12), // "DataReceived"
QT_MOC_LITERAL(10, 98, 13), // "const qint16*"
QT_MOC_LITERAL(11, 112, 4), // "data"
QT_MOC_LITERAL(12, 117, 5), // "Error"
QT_MOC_LITERAL(13, 123, 3), // "msg"
QT_MOC_LITERAL(14, 127, 18), // "DepthInfoAvailable"
QT_MOC_LITERAL(15, 146, 10), // "z_movement"
QT_MOC_LITERAL(16, 157, 5), // "depth"
QT_MOC_LITERAL(17, 163, 18), // "FocusDataAvailable"
QT_MOC_LITERAL(18, 182, 6), // "float*"
QT_MOC_LITERAL(19, 189, 5), // "nsize"
QT_MOC_LITERAL(20, 195, 20), // "SurfaceDataAvailable"
QT_MOC_LITERAL(21, 216, 6), // "nStart"
QT_MOC_LITERAL(22, 223, 4), // "nEnd"
QT_MOC_LITERAL(23, 228, 18), // "PhaseDataAvailable"
QT_MOC_LITERAL(24, 247, 20), // "FocusFittingProgress"
QT_MOC_LITERAL(25, 268, 1), // "n"
QT_MOC_LITERAL(26, 270, 22), // "GetReconstructionState"
QT_MOC_LITERAL(27, 293, 15), // "UpdateReference"
QT_MOC_LITERAL(28, 309, 10), // "Bscan_Orig"
QT_MOC_LITERAL(29, 320, 7), // "Process"
QT_MOC_LITERAL(30, 328, 11), // "SetDataInfo"
QT_MOC_LITERAL(31, 340, 4), // "info"
QT_MOC_LITERAL(32, 345, 7), // "SetMode"
QT_MOC_LITERAL(33, 353, 5), // "nMode"
QT_MOC_LITERAL(34, 359, 11), // "ReceiveData"
QT_MOC_LITERAL(35, 371, 18), // "SetSpectralShaping"
QT_MOC_LITERAL(36, 390, 5), // "value"
QT_MOC_LITERAL(37, 396, 7), // "nMethod"
QT_MOC_LITERAL(38, 404, 9), // "SetUseLog"
QT_MOC_LITERAL(39, 414, 6), // "useLog"
QT_MOC_LITERAL(40, 421, 21), // "UpdateSpectralShaping"
QT_MOC_LITERAL(41, 443, 5), // "bscan"
QT_MOC_LITERAL(42, 449, 20) // "OnSourceDataReceived"

    },
    "DataProcessor\0ReferenceReady\0\0"
    "DataAvailable\0const float*\0buffer\0"
    "nSize\0nFrame\0nScanId\0DataReceived\0"
    "const qint16*\0data\0Error\0msg\0"
    "DepthInfoAvailable\0z_movement\0depth\0"
    "FocusDataAvailable\0float*\0nsize\0"
    "SurfaceDataAvailable\0nStart\0nEnd\0"
    "PhaseDataAvailable\0FocusFittingProgress\0"
    "n\0GetReconstructionState\0UpdateReference\0"
    "Bscan_Orig\0Process\0SetDataInfo\0info\0"
    "SetMode\0nMode\0ReceiveData\0SetSpectralShaping\0"
    "value\0nMethod\0SetUseLog\0useLog\0"
    "UpdateSpectralShaping\0bscan\0"
    "OnSourceDataReceived"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_DataProcessor[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      19,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       9,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,  109,    2, 0x06 /* Public */,
       3,    4,  110,    2, 0x06 /* Public */,
       9,    4,  119,    2, 0x06 /* Public */,
      12,    1,  128,    2, 0x06 /* Public */,
      14,    2,  131,    2, 0x06 /* Public */,
      17,    2,  136,    2, 0x06 /* Public */,
      20,    4,  141,    2, 0x06 /* Public */,
      23,    3,  150,    2, 0x06 /* Public */,
      24,    1,  157,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      26,    0,  160,    2, 0x0a /* Public */,
      27,    1,  161,    2, 0x0a /* Public */,
      29,    0,  164,    2, 0x0a /* Public */,
      30,    1,  165,    2, 0x0a /* Public */,
      32,    1,  168,    2, 0x0a /* Public */,
      34,    4,  171,    2, 0x0a /* Public */,
      35,    2,  180,    2, 0x0a /* Public */,
      38,    1,  185,    2, 0x0a /* Public */,
      40,    1,  188,    2, 0x0a /* Public */,
      42,    4,  191,    2, 0x09 /* Protected */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 4, QMetaType::Int, QMetaType::Int, QMetaType::LongLong,    5,    6,    7,    8,
    QMetaType::Void, 0x80000000 | 10, QMetaType::Int, QMetaType::Int, QMetaType::LongLong,   11,    6,    7,    8,
    QMetaType::Void, QMetaType::QString,   13,
    QMetaType::Void, QMetaType::Double, QMetaType::Double,   15,   16,
    QMetaType::Void, 0x80000000 | 18, QMetaType::Int,   11,   19,
    QMetaType::Void, 0x80000000 | 18, QMetaType::Int, QMetaType::Int, QMetaType::Int,   11,   19,   21,   22,
    QMetaType::Void, 0x80000000 | 18, QMetaType::Int, QMetaType::Int,   11,   19,    7,
    QMetaType::Void, QMetaType::Int,   25,

 // slots: parameters
    QMetaType::QVariantMap,
    QMetaType::Void, 0x80000000 | 18,   28,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QVariantMap,   31,
    QMetaType::Void, QMetaType::Int,   33,
    QMetaType::Void, 0x80000000 | 10, QMetaType::Int, QMetaType::Int, QMetaType::LongLong,   11,    6,    7,    8,
    QMetaType::Void, QMetaType::Bool, QMetaType::Int,   36,   37,
    QMetaType::Void, QMetaType::Bool,   39,
    QMetaType::Void, 0x80000000 | 18,   41,
    QMetaType::Void, 0x80000000 | 10, QMetaType::Int, QMetaType::Int, QMetaType::LongLong,   11,    6,    7,    8,

       0        // eod
};

void DataProcessor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<DataProcessor *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->ReferenceReady(); break;
        case 1: _t->DataAvailable((*reinterpret_cast< const float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< qlonglong(*)>(_a[4]))); break;
        case 2: _t->DataReceived((*reinterpret_cast< const qint16*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< qlonglong(*)>(_a[4]))); break;
        case 3: _t->Error((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 4: _t->DepthInfoAvailable((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2]))); break;
        case 5: _t->FocusDataAvailable((*reinterpret_cast< float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 6: _t->SurfaceDataAvailable((*reinterpret_cast< float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< int(*)>(_a[4]))); break;
        case 7: _t->PhaseDataAvailable((*reinterpret_cast< float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3]))); break;
        case 8: _t->FocusFittingProgress((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 9: { QVariantMap _r = _t->GetReconstructionState();
            if (_a[0]) *reinterpret_cast< QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 10: _t->UpdateReference((*reinterpret_cast< float*(*)>(_a[1]))); break;
        case 11: _t->Process(); break;
        case 12: _t->SetDataInfo((*reinterpret_cast< const QVariantMap(*)>(_a[1]))); break;
        case 13: _t->SetMode((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 14: _t->ReceiveData((*reinterpret_cast< const qint16*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< qlonglong(*)>(_a[4]))); break;
        case 15: _t->SetSpectralShaping((*reinterpret_cast< bool(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 16: _t->SetUseLog((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 17: _t->UpdateSpectralShaping((*reinterpret_cast< float*(*)>(_a[1]))); break;
        case 18: _t->OnSourceDataReceived((*reinterpret_cast< const qint16*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< qlonglong(*)>(_a[4]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (DataProcessor::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessor::ReferenceReady)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (DataProcessor::*)(const float * , int , int , qlonglong );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessor::DataAvailable)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (DataProcessor::*)(const qint16 * , int , int , qlonglong );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessor::DataReceived)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (DataProcessor::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessor::Error)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (DataProcessor::*)(double , double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessor::DepthInfoAvailable)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (DataProcessor::*)(float * , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessor::FocusDataAvailable)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (DataProcessor::*)(float * , int , int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessor::SurfaceDataAvailable)) {
                *result = 6;
                return;
            }
        }
        {
            using _t = void (DataProcessor::*)(float * , int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessor::PhaseDataAvailable)) {
                *result = 7;
                return;
            }
        }
        {
            using _t = void (DataProcessor::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataProcessor::FocusFittingProgress)) {
                *result = 8;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject DataProcessor::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_DataProcessor.data,
    qt_meta_data_DataProcessor,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *DataProcessor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DataProcessor::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_DataProcessor.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int DataProcessor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 19)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 19;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 19)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 19;
    }
    return _id;
}

// SIGNAL 0
void DataProcessor::ReferenceReady()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void DataProcessor::DataAvailable(const float * _t1, int _t2, int _t3, qlonglong _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void DataProcessor::DataReceived(const qint16 * _t1, int _t2, int _t3, qlonglong _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void DataProcessor::Error(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void DataProcessor::DepthInfoAvailable(double _t1, double _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void DataProcessor::FocusDataAvailable(float * _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}

// SIGNAL 6
void DataProcessor::SurfaceDataAvailable(float * _t1, int _t2, int _t3, int _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 6, _a);
}

// SIGNAL 7
void DataProcessor::PhaseDataAvailable(float * _t1, int _t2, int _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 7, _a);
}

// SIGNAL 8
void DataProcessor::FocusFittingProgress(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 8, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
