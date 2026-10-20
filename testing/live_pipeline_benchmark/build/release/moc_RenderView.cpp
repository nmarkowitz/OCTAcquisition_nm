/****************************************************************************
** Meta object code from reading C++ file 'RenderView.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../../src/RenderView.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#include <QtCore/QVector>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'RenderView.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_RenderView_t {
    QByteArrayData data[32];
    char stringdata0[368];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_RenderView_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_RenderView_t qt_meta_stringdata_RenderView = {
    {
QT_MOC_LITERAL(0, 0, 10), // "RenderView"
QT_MOC_LITERAL(1, 11, 18), // "WindowRangeChanged"
QT_MOC_LITERAL(2, 30, 0), // ""
QT_MOC_LITERAL(3, 31, 4), // "dMin"
QT_MOC_LITERAL(4, 36, 4), // "dMax"
QT_MOC_LITERAL(5, 41, 11), // "OnDataReady"
QT_MOC_LITERAL(6, 53, 12), // "const float*"
QT_MOC_LITERAL(7, 66, 6), // "buffer"
QT_MOC_LITERAL(8, 73, 5), // "nsize"
QT_MOC_LITERAL(9, 79, 13), // "nframe_number"
QT_MOC_LITERAL(10, 93, 10), // "bFromSlice"
QT_MOC_LITERAL(11, 104, 16), // "OnSliceDataReady"
QT_MOC_LITERAL(12, 121, 11), // "const char*"
QT_MOC_LITERAL(13, 133, 11), // "SetDataInfo"
QT_MOC_LITERAL(14, 145, 4), // "info"
QT_MOC_LITERAL(15, 150, 5), // "Reset"
QT_MOC_LITERAL(16, 156, 12), // "SetViewPlane"
QT_MOC_LITERAL(17, 169, 6), // "nPlane"
QT_MOC_LITERAL(18, 176, 27), // "OnSurfaceFocusDataAvailable"
QT_MOC_LITERAL(19, 204, 6), // "float*"
QT_MOC_LITERAL(20, 211, 4), // "data"
QT_MOC_LITERAL(21, 216, 6), // "nStart"
QT_MOC_LITERAL(22, 223, 4), // "nEnd"
QT_MOC_LITERAL(23, 228, 19), // "SetImageWindowRange"
QT_MOC_LITERAL(24, 248, 11), // "bSendSignal"
QT_MOC_LITERAL(25, 260, 22), // "SetImageWindowRangeMin"
QT_MOC_LITERAL(26, 283, 3), // "val"
QT_MOC_LITERAL(27, 287, 22), // "SetImageWindowRangeMax"
QT_MOC_LITERAL(28, 310, 29), // "OnSurfaceFindingDataAvailable"
QT_MOC_LITERAL(29, 340, 14), // "QVector<float>"
QT_MOC_LITERAL(30, 355, 6), // "offset"
QT_MOC_LITERAL(31, 362, 5) // "depth"

    },
    "RenderView\0WindowRangeChanged\0\0dMin\0"
    "dMax\0OnDataReady\0const float*\0buffer\0"
    "nsize\0nframe_number\0bFromSlice\0"
    "OnSliceDataReady\0const char*\0SetDataInfo\0"
    "info\0Reset\0SetViewPlane\0nPlane\0"
    "OnSurfaceFocusDataAvailable\0float*\0"
    "data\0nStart\0nEnd\0SetImageWindowRange\0"
    "bSendSignal\0SetImageWindowRangeMin\0"
    "val\0SetImageWindowRangeMax\0"
    "OnSurfaceFindingDataAvailable\0"
    "QVector<float>\0offset\0depth"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_RenderView[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      15,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   89,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       5,    4,   94,    2, 0x0a /* Public */,
       5,    3,  103,    2, 0x2a /* Public | MethodCloned */,
      11,    1,  110,    2, 0x0a /* Public */,
      13,    1,  113,    2, 0x0a /* Public */,
      15,    0,  116,    2, 0x0a /* Public */,
      16,    1,  117,    2, 0x0a /* Public */,
      18,    4,  120,    2, 0x0a /* Public */,
      18,    3,  129,    2, 0x2a /* Public | MethodCloned */,
      18,    2,  136,    2, 0x2a /* Public | MethodCloned */,
      23,    3,  141,    2, 0x0a /* Public */,
      23,    2,  148,    2, 0x2a /* Public | MethodCloned */,
      25,    1,  153,    2, 0x0a /* Public */,
      27,    1,  156,    2, 0x0a /* Public */,
      28,    4,  159,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Double, QMetaType::Double,    3,    4,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 6, QMetaType::Int, QMetaType::Int, QMetaType::Bool,    7,    8,    9,   10,
    QMetaType::Void, 0x80000000 | 6, QMetaType::Int, QMetaType::Int,    7,    8,    9,
    QMetaType::Void, 0x80000000 | 12,    7,
    QMetaType::Void, QMetaType::QVariantMap,   14,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,   17,
    QMetaType::Void, 0x80000000 | 19, QMetaType::Int, QMetaType::Int, QMetaType::Int,   20,    8,   21,   22,
    QMetaType::Void, 0x80000000 | 19, QMetaType::Int, QMetaType::Int,   20,    8,   21,
    QMetaType::Void, 0x80000000 | 19, QMetaType::Int,   20,    8,
    QMetaType::Void, QMetaType::Double, QMetaType::Double, QMetaType::Bool,    3,    4,   24,
    QMetaType::Void, QMetaType::Double, QMetaType::Double,    3,    4,
    QMetaType::Void, QMetaType::Double,   26,
    QMetaType::Void, QMetaType::Double,   26,
    QMetaType::Void, 0x80000000 | 29, QMetaType::Int, QMetaType::Int, QMetaType::Int,   20,    8,   30,   31,

       0        // eod
};

void RenderView::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<RenderView *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->WindowRangeChanged((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2]))); break;
        case 1: _t->OnDataReady((*reinterpret_cast< const float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< bool(*)>(_a[4]))); break;
        case 2: _t->OnDataReady((*reinterpret_cast< const float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3]))); break;
        case 3: _t->OnSliceDataReady((*reinterpret_cast< const char*(*)>(_a[1]))); break;
        case 4: _t->SetDataInfo((*reinterpret_cast< const QVariantMap(*)>(_a[1]))); break;
        case 5: _t->Reset(); break;
        case 6: _t->SetViewPlane((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 7: _t->OnSurfaceFocusDataAvailable((*reinterpret_cast< float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< int(*)>(_a[4]))); break;
        case 8: _t->OnSurfaceFocusDataAvailable((*reinterpret_cast< float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3]))); break;
        case 9: _t->OnSurfaceFocusDataAvailable((*reinterpret_cast< float*(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 10: _t->SetImageWindowRange((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< bool(*)>(_a[3]))); break;
        case 11: _t->SetImageWindowRange((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2]))); break;
        case 12: _t->SetImageWindowRangeMin((*reinterpret_cast< double(*)>(_a[1]))); break;
        case 13: _t->SetImageWindowRangeMax((*reinterpret_cast< double(*)>(_a[1]))); break;
        case 14: _t->OnSurfaceFindingDataAvailable((*reinterpret_cast< const QVector<float>(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< int(*)>(_a[4]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 14:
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
            using _t = void (RenderView::*)(double , double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&RenderView::WindowRangeChanged)) {
                *result = 0;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject RenderView::staticMetaObject = { {
    QMetaObject::SuperData::link<QVTKWidget::staticMetaObject>(),
    qt_meta_stringdata_RenderView.data,
    qt_meta_data_RenderView,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *RenderView::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *RenderView::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_RenderView.stringdata0))
        return static_cast<void*>(this);
    return QVTKWidget::qt_metacast(_clname);
}

int RenderView::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QVTKWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 15)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 15;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 15)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 15;
    }
    return _id;
}

// SIGNAL 0
void RenderView::WindowRangeChanged(double _t1, double _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
