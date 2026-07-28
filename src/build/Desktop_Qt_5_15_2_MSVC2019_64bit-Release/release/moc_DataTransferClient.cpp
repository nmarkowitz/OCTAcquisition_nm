/****************************************************************************
** Meta object code from reading C++ file 'DataTransferClient.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../DataTransferClient.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'DataTransferClient.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_DataTransferClient_t {
    QByteArrayData data[11];
    char stringdata0[141];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_DataTransferClient_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_DataTransferClient_t qt_meta_stringdata_DataTransferClient = {
    {
QT_MOC_LITERAL(0, 0, 18), // "DataTransferClient"
QT_MOC_LITERAL(1, 19, 22), // "QueueCheckingRequested"
QT_MOC_LITERAL(2, 42, 0), // ""
QT_MOC_LITERAL(3, 43, 21), // "OnTextMessageReceived"
QT_MOC_LITERAL(4, 65, 7), // "message"
QT_MOC_LITERAL(5, 73, 9), // "SendFiles"
QT_MOC_LITERAL(6, 83, 8), // "filelist"
QT_MOC_LITERAL(7, 92, 10), // "CheckQueue"
QT_MOC_LITERAL(8, 103, 10), // "ClearQueue"
QT_MOC_LITERAL(9, 114, 11), // "OnConnected"
QT_MOC_LITERAL(10, 126, 14) // "OnDisconnected"

    },
    "DataTransferClient\0QueueCheckingRequested\0"
    "\0OnTextMessageReceived\0message\0SendFiles\0"
    "filelist\0CheckQueue\0ClearQueue\0"
    "OnConnected\0OnDisconnected"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_DataTransferClient[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       7,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   49,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       3,    1,   50,    2, 0x0a /* Public */,
       5,    1,   53,    2, 0x0a /* Public */,
       7,    0,   56,    2, 0x0a /* Public */,
       8,    0,   57,    2, 0x0a /* Public */,
       9,    0,   58,    2, 0x0a /* Public */,
      10,    0,   59,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void, QMetaType::QString,    4,
    QMetaType::Void, QMetaType::QStringList,    6,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void DataTransferClient::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<DataTransferClient *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->QueueCheckingRequested(); break;
        case 1: _t->OnTextMessageReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 2: _t->SendFiles((*reinterpret_cast< const QStringList(*)>(_a[1]))); break;
        case 3: _t->CheckQueue(); break;
        case 4: _t->ClearQueue(); break;
        case 5: _t->OnConnected(); break;
        case 6: _t->OnDisconnected(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (DataTransferClient::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DataTransferClient::QueueCheckingRequested)) {
                *result = 0;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject DataTransferClient::staticMetaObject = { {
    QMetaObject::SuperData::link<OCTClient::staticMetaObject>(),
    qt_meta_stringdata_DataTransferClient.data,
    qt_meta_data_DataTransferClient,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *DataTransferClient::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DataTransferClient::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_DataTransferClient.stringdata0))
        return static_cast<void*>(this);
    return OCTClient::qt_metacast(_clname);
}

int DataTransferClient::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = OCTClient::qt_metacall(_c, _id, _a);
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
void DataTransferClient::QueueCheckingRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
