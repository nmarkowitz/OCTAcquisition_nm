/****************************************************************************
** Meta object code from reading C++ file 'MapProcessor.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../../src/MapProcessor.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#include <QtCore/QVector>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'MapProcessor.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_MapProcessor_t {
    QByteArrayData data[17];
    char stringdata0[214];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MapProcessor_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MapProcessor_t qt_meta_stringdata_MapProcessor = {
    {
QT_MOC_LITERAL(0, 0, 12), // "MapProcessor"
QT_MOC_LITERAL(1, 13, 14), // "FrameDataReady"
QT_MOC_LITERAL(2, 28, 0), // ""
QT_MOC_LITERAL(3, 29, 6), // "nframe"
QT_MOC_LITERAL(4, 36, 15), // "VolumeProcessed"
QT_MOC_LITERAL(5, 52, 7), // "scan_id"
QT_MOC_LITERAL(6, 60, 5), // "Error"
QT_MOC_LITERAL(7, 66, 3), // "msg"
QT_MOC_LITERAL(8, 70, 9), // "MapsSaved"
QT_MOC_LITERAL(9, 80, 9), // "filenames"
QT_MOC_LITERAL(10, 90, 8), // "m_scanId"
QT_MOC_LITERAL(11, 99, 18), // "MapSavingRequested"
QT_MOC_LITERAL(12, 118, 27), // "SurfaceFindingDataAvailable"
QT_MOC_LITERAL(13, 146, 14), // "QVector<float>"
QT_MOC_LITERAL(14, 161, 18), // "WriteProcessedMaps"
QT_MOC_LITERAL(15, 180, 12), // "ProcessFrame"
QT_MOC_LITERAL(16, 193, 20) // "DoWriteProcessedMaps"

    },
    "MapProcessor\0FrameDataReady\0\0nframe\0"
    "VolumeProcessed\0scan_id\0Error\0msg\0"
    "MapsSaved\0filenames\0m_scanId\0"
    "MapSavingRequested\0SurfaceFindingDataAvailable\0"
    "QVector<float>\0WriteProcessedMaps\0"
    "ProcessFrame\0DoWriteProcessedMaps"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MapProcessor[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       9,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       6,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   59,    2, 0x06 /* Public */,
       4,    1,   62,    2, 0x06 /* Public */,
       6,    1,   65,    2, 0x06 /* Public */,
       8,    2,   68,    2, 0x06 /* Public */,
      11,    0,   73,    2, 0x06 /* Public */,
      12,    4,   74,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      14,    0,   83,    2, 0x0a /* Public */,
      15,    1,   84,    2, 0x08 /* Private */,
      16,    0,   87,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int,    3,
    QMetaType::Void, QMetaType::LongLong,    5,
    QMetaType::Void, QMetaType::QString,    7,
    QMetaType::Void, QMetaType::QStringList, QMetaType::LongLong,    9,   10,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 13, QMetaType::Int, QMetaType::Int, QMetaType::Int,    2,    2,    2,    2,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,    3,
    QMetaType::Void,

       0        // eod
};

void MapProcessor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<MapProcessor *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->FrameDataReady((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 1: _t->VolumeProcessed((*reinterpret_cast< qlonglong(*)>(_a[1]))); break;
        case 2: _t->Error((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 3: _t->MapsSaved((*reinterpret_cast< const QStringList(*)>(_a[1])),(*reinterpret_cast< qlonglong(*)>(_a[2]))); break;
        case 4: _t->MapSavingRequested(); break;
        case 5: _t->SurfaceFindingDataAvailable((*reinterpret_cast< const QVector<float>(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< int(*)>(_a[4]))); break;
        case 6: _t->WriteProcessedMaps(); break;
        case 7: _t->ProcessFrame((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 8: _t->DoWriteProcessedMaps(); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 5:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<float> >(); break;
            }
            break;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (MapProcessor::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MapProcessor::FrameDataReady)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (MapProcessor::*)(qlonglong );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MapProcessor::VolumeProcessed)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (MapProcessor::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MapProcessor::Error)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (MapProcessor::*)(const QStringList & , qlonglong );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MapProcessor::MapsSaved)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (MapProcessor::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MapProcessor::MapSavingRequested)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (MapProcessor::*)(const QVector<float> & , int , int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MapProcessor::SurfaceFindingDataAvailable)) {
                *result = 5;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject MapProcessor::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_MapProcessor.data,
    qt_meta_data_MapProcessor,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *MapProcessor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MapProcessor::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MapProcessor.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int MapProcessor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 9)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 9;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 9)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 9;
    }
    return _id;
}

// SIGNAL 0
void MapProcessor::FrameDataReady(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void MapProcessor::VolumeProcessed(qlonglong _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void MapProcessor::Error(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void MapProcessor::MapsSaved(const QStringList & _t1, qlonglong _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void MapProcessor::MapSavingRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void MapProcessor::SurfaceFindingDataAvailable(const QVector<float> & _t1, int _t2, int _t3, int _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
