/****************************************************************************
** Meta object code from reading C++ file 'PanelScanPattern.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../PanelScanPattern.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'PanelScanPattern.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_PanelScanPattern_t {
    QByteArrayData data[10];
    char stringdata0[119];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_PanelScanPattern_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_PanelScanPattern_t qt_meta_stringdata_PanelScanPattern = {
    {
QT_MOC_LITERAL(0, 0, 16), // "PanelScanPattern"
QT_MOC_LITERAL(1, 17, 14), // "SettingChanged"
QT_MOC_LITERAL(2, 32, 0), // ""
QT_MOC_LITERAL(3, 33, 4), // "name"
QT_MOC_LITERAL(4, 38, 8), // "UpdateUI"
QT_MOC_LITERAL(5, 47, 13), // "OnSpinBoxSize"
QT_MOC_LITERAL(6, 61, 3), // "val"
QT_MOC_LITERAL(7, 65, 12), // "OnSpinBoxFOV"
QT_MOC_LITERAL(8, 78, 18), // "OnSpinBoxPixelSize"
QT_MOC_LITERAL(9, 97, 21) // "OnControlValueChanged"

    },
    "PanelScanPattern\0SettingChanged\0\0name\0"
    "UpdateUI\0OnSpinBoxSize\0val\0OnSpinBoxFOV\0"
    "OnSpinBoxPixelSize\0OnControlValueChanged"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_PanelScanPattern[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       6,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   44,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       4,    0,   47,    2, 0x0a /* Public */,
       5,    1,   48,    2, 0x0a /* Public */,
       7,    1,   51,    2, 0x0a /* Public */,
       8,    1,   54,    2, 0x0a /* Public */,
       9,    0,   57,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,    6,
    QMetaType::Void, QMetaType::Double,    6,
    QMetaType::Void, QMetaType::Double,    6,
    QMetaType::Void,

       0        // eod
};

void PanelScanPattern::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<PanelScanPattern *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->SettingChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 1: _t->UpdateUI(); break;
        case 2: _t->OnSpinBoxSize((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 3: _t->OnSpinBoxFOV((*reinterpret_cast< double(*)>(_a[1]))); break;
        case 4: _t->OnSpinBoxPixelSize((*reinterpret_cast< double(*)>(_a[1]))); break;
        case 5: _t->OnControlValueChanged(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (PanelScanPattern::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&PanelScanPattern::SettingChanged)) {
                *result = 0;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject PanelScanPattern::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_PanelScanPattern.data,
    qt_meta_data_PanelScanPattern,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *PanelScanPattern::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *PanelScanPattern::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_PanelScanPattern.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int PanelScanPattern::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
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
void PanelScanPattern::SettingChanged(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
