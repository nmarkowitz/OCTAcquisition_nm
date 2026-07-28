/****************************************************************************
** Meta object code from reading C++ file 'DialogSettings.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../DialogSettings.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'DialogSettings.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_DialogSettings_t {
    QByteArrayData data[13];
    char stringdata0[251];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_DialogSettings_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_DialogSettings_t qt_meta_stringdata_DialogSettings = {
    {
QT_MOC_LITERAL(0, 0, 14), // "DialogSettings"
QT_MOC_LITERAL(1, 15, 27), // "OnButtonChangeDatasetFolder"
QT_MOC_LITERAL(2, 43, 0), // ""
QT_MOC_LITERAL(3, 44, 26), // "OnButtonChangeExportFolder"
QT_MOC_LITERAL(4, 71, 4), // "OnOK"
QT_MOC_LITERAL(5, 76, 20), // "OnComboStorageFormat"
QT_MOC_LITERAL(6, 97, 1), // "n"
QT_MOC_LITERAL(7, 99, 25), // "OnCheckBoxSaveComplexData"
QT_MOC_LITERAL(8, 125, 1), // "b"
QT_MOC_LITERAL(9, 127, 23), // "OnCheckBoxSave2DMapOnly"
QT_MOC_LITERAL(10, 151, 29), // "OnCheckBoxSaveCropped3DVolume"
QT_MOC_LITERAL(11, 181, 34), // "OnCheckBoxSaveCropped3DVolume..."
QT_MOC_LITERAL(12, 216, 34) // "OnCheckBoxSaveCropped3DVolume..."

    },
    "DialogSettings\0OnButtonChangeDatasetFolder\0"
    "\0OnButtonChangeExportFolder\0OnOK\0"
    "OnComboStorageFormat\0n\0OnCheckBoxSaveComplexData\0"
    "b\0OnCheckBoxSave2DMapOnly\0"
    "OnCheckBoxSaveCropped3DVolume\0"
    "OnCheckBoxSaveCropped3DVolumeFocus\0"
    "OnCheckBoxSaveCropped3DVolumeFixed"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_DialogSettings[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       9,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    0,   59,    2, 0x0a /* Public */,
       3,    0,   60,    2, 0x0a /* Public */,
       4,    0,   61,    2, 0x0a /* Public */,
       5,    1,   62,    2, 0x0a /* Public */,
       7,    1,   65,    2, 0x0a /* Public */,
       9,    1,   68,    2, 0x0a /* Public */,
      10,    1,   71,    2, 0x0a /* Public */,
      11,    1,   74,    2, 0x0a /* Public */,
      12,    1,   77,    2, 0x0a /* Public */,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,    6,
    QMetaType::Void, QMetaType::Bool,    8,
    QMetaType::Void, QMetaType::Bool,    8,
    QMetaType::Void, QMetaType::Bool,    8,
    QMetaType::Void, QMetaType::Bool,    8,
    QMetaType::Void, QMetaType::Bool,    8,

       0        // eod
};

void DialogSettings::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<DialogSettings *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->OnButtonChangeDatasetFolder(); break;
        case 1: _t->OnButtonChangeExportFolder(); break;
        case 2: _t->OnOK(); break;
        case 3: _t->OnComboStorageFormat((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 4: _t->OnCheckBoxSaveComplexData((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 5: _t->OnCheckBoxSave2DMapOnly((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 6: _t->OnCheckBoxSaveCropped3DVolume((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 7: _t->OnCheckBoxSaveCropped3DVolumeFocus((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 8: _t->OnCheckBoxSaveCropped3DVolumeFixed((*reinterpret_cast< bool(*)>(_a[1]))); break;
        default: ;
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject DialogSettings::staticMetaObject = { {
    QMetaObject::SuperData::link<QDialog::staticMetaObject>(),
    qt_meta_stringdata_DialogSettings.data,
    qt_meta_data_DialogSettings,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *DialogSettings::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DialogSettings::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_DialogSettings.stringdata0))
        return static_cast<void*>(this);
    return QDialog::qt_metacast(_clname);
}

int DialogSettings::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDialog::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 9)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 9;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 9)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 9;
    }
    return _id;
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
