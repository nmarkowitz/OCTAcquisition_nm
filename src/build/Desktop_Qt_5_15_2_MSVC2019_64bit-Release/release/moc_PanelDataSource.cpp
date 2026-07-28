/****************************************************************************
** Meta object code from reading C++ file 'PanelDataSource.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../PanelDataSource.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'PanelDataSource.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_PanelDataSource_t {
    QByteArrayData data[11];
    char stringdata0[153];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_PanelDataSource_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_PanelDataSource_t qt_meta_stringdata_PanelDataSource = {
    {
QT_MOC_LITERAL(0, 0, 15), // "PanelDataSource"
QT_MOC_LITERAL(1, 16, 13), // "SourceChanged"
QT_MOC_LITERAL(2, 30, 0), // ""
QT_MOC_LITERAL(3, 31, 11), // "source_name"
QT_MOC_LITERAL(4, 43, 16), // "Source0Activated"
QT_MOC_LITERAL(5, 60, 10), // "bActivated"
QT_MOC_LITERAL(6, 71, 16), // "Source1Activated"
QT_MOC_LITERAL(7, 88, 22), // "ExternalTriggerChanged"
QT_MOC_LITERAL(8, 111, 5), // "bFlag"
QT_MOC_LITERAL(9, 117, 21), // "OutputCombinedChanged"
QT_MOC_LITERAL(10, 139, 13) // "bCombinedOnly"

    },
    "PanelDataSource\0SourceChanged\0\0"
    "source_name\0Source0Activated\0bActivated\0"
    "Source1Activated\0ExternalTriggerChanged\0"
    "bFlag\0OutputCombinedChanged\0bCombinedOnly"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_PanelDataSource[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       5,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       5,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   39,    2, 0x06 /* Public */,
       4,    1,   42,    2, 0x06 /* Public */,
       6,    1,   45,    2, 0x06 /* Public */,
       7,    1,   48,    2, 0x06 /* Public */,
       9,    1,   51,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, QMetaType::Bool,    5,
    QMetaType::Void, QMetaType::Bool,    5,
    QMetaType::Void, QMetaType::Bool,    8,
    QMetaType::Void, QMetaType::Bool,   10,

       0        // eod
};

void PanelDataSource::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<PanelDataSource *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->SourceChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 1: _t->Source0Activated((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 2: _t->Source1Activated((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 3: _t->ExternalTriggerChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 4: _t->OutputCombinedChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (PanelDataSource::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&PanelDataSource::SourceChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (PanelDataSource::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&PanelDataSource::Source0Activated)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (PanelDataSource::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&PanelDataSource::Source1Activated)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (PanelDataSource::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&PanelDataSource::ExternalTriggerChanged)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (PanelDataSource::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&PanelDataSource::OutputCombinedChanged)) {
                *result = 4;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject PanelDataSource::staticMetaObject = { {
    QMetaObject::SuperData::link<QFrame::staticMetaObject>(),
    qt_meta_stringdata_PanelDataSource.data,
    qt_meta_data_PanelDataSource,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *PanelDataSource::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *PanelDataSource::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_PanelDataSource.stringdata0))
        return static_cast<void*>(this);
    return QFrame::qt_metacast(_clname);
}

int PanelDataSource::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QFrame::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 5)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 5;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 5)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 5;
    }
    return _id;
}

// SIGNAL 0
void PanelDataSource::SourceChanged(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void PanelDataSource::Source0Activated(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void PanelDataSource::Source1Activated(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void PanelDataSource::ExternalTriggerChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void PanelDataSource::OutputCombinedChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
