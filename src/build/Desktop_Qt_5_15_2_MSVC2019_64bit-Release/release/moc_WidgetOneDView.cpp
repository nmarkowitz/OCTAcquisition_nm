/****************************************************************************
** Meta object code from reading C++ file 'WidgetOneDView.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../WidgetOneDView.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'WidgetOneDView.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_WidgetOneDView_t {
    QByteArrayData data[18];
    char stringdata0[229];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_WidgetOneDView_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_WidgetOneDView_t qt_meta_stringdata_WidgetOneDView = {
    {
QT_MOC_LITERAL(0, 0, 14), // "WidgetOneDView"
QT_MOC_LITERAL(1, 15, 7), // "SetData"
QT_MOC_LITERAL(2, 23, 0), // ""
QT_MOC_LITERAL(3, 24, 13), // "const qint16*"
QT_MOC_LITERAL(4, 38, 3), // "raw"
QT_MOC_LITERAL(5, 42, 12), // "const float*"
QT_MOC_LITERAL(6, 55, 9), // "processed"
QT_MOC_LITERAL(7, 65, 5), // "nsize"
QT_MOC_LITERAL(8, 71, 12), // "frame_number"
QT_MOC_LITERAL(9, 84, 5), // "Reset"
QT_MOC_LITERAL(10, 90, 18), // "OnCheckBoxSpectrum"
QT_MOC_LITERAL(11, 109, 4), // "show"
QT_MOC_LITERAL(12, 114, 17), // "OnCheckBoxProfile"
QT_MOC_LITERAL(13, 132, 22), // "OnButtonSaveScreenshot"
QT_MOC_LITERAL(14, 155, 11), // "SetDataInfo"
QT_MOC_LITERAL(15, 167, 4), // "info"
QT_MOC_LITERAL(16, 172, 27), // "OnEditSpectralReturnPressed"
QT_MOC_LITERAL(17, 200, 28) // "OnEditProcessedReturnPressed"

    },
    "WidgetOneDView\0SetData\0\0const qint16*\0"
    "raw\0const float*\0processed\0nsize\0"
    "frame_number\0Reset\0OnCheckBoxSpectrum\0"
    "show\0OnCheckBoxProfile\0OnButtonSaveScreenshot\0"
    "SetDataInfo\0info\0OnEditSpectralReturnPressed\0"
    "OnEditProcessedReturnPressed"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_WidgetOneDView[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       8,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    4,   54,    2, 0x0a /* Public */,
       9,    0,   63,    2, 0x0a /* Public */,
      10,    1,   64,    2, 0x0a /* Public */,
      12,    1,   67,    2, 0x0a /* Public */,
      13,    0,   70,    2, 0x0a /* Public */,
      14,    1,   71,    2, 0x0a /* Public */,
      16,    0,   74,    2, 0x0a /* Public */,
      17,    0,   75,    2, 0x0a /* Public */,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 3, 0x80000000 | 5, QMetaType::Int, QMetaType::Int,    4,    6,    7,    8,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,   11,
    QMetaType::Void, QMetaType::Bool,   11,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QVariantMap,   15,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void WidgetOneDView::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<WidgetOneDView *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->SetData((*reinterpret_cast< const qint16*(*)>(_a[1])),(*reinterpret_cast< const float*(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< int(*)>(_a[4]))); break;
        case 1: _t->Reset(); break;
        case 2: _t->OnCheckBoxSpectrum((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 3: _t->OnCheckBoxProfile((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 4: _t->OnButtonSaveScreenshot(); break;
        case 5: _t->SetDataInfo((*reinterpret_cast< const QVariantMap(*)>(_a[1]))); break;
        case 6: _t->OnEditSpectralReturnPressed(); break;
        case 7: _t->OnEditProcessedReturnPressed(); break;
        default: ;
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject WidgetOneDView::staticMetaObject = { {
    QMetaObject::SuperData::link<QFrame::staticMetaObject>(),
    qt_meta_stringdata_WidgetOneDView.data,
    qt_meta_data_WidgetOneDView,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *WidgetOneDView::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *WidgetOneDView::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_WidgetOneDView.stringdata0))
        return static_cast<void*>(this);
    return QFrame::qt_metacast(_clname);
}

int WidgetOneDView::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QFrame::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 8)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 8;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 8)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 8;
    }
    return _id;
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
