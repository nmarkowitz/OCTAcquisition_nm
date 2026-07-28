/****************************************************************************
** Meta object code from reading C++ file 'OCTClient.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../OCTClient.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'OCTClient.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_OCTClient_t {
    QByteArrayData data[23];
    char stringdata0[257];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_OCTClient_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_OCTClient_t qt_meta_stringdata_OCTClient = {
    {
QT_MOC_LITERAL(0, 0, 9), // "OCTClient"
QT_MOC_LITERAL(1, 10, 9), // "Connected"
QT_MOC_LITERAL(2, 20, 0), // ""
QT_MOC_LITERAL(3, 21, 10), // "bConnected"
QT_MOC_LITERAL(4, 32, 12), // "Disconnected"
QT_MOC_LITERAL(5, 45, 13), // "ScanRequested"
QT_MOC_LITERAL(6, 59, 9), // "b2ndAngle"
QT_MOC_LITERAL(7, 69, 5), // "Error"
QT_MOC_LITERAL(8, 75, 9), // "error_msg"
QT_MOC_LITERAL(9, 85, 16), // "ConnectRequested"
QT_MOC_LITERAL(10, 102, 19), // "DisconnectRequested"
QT_MOC_LITERAL(11, 122, 20), // "TextMessageRequested"
QT_MOC_LITERAL(12, 143, 3), // "msg"
QT_MOC_LITERAL(13, 147, 7), // "Connect"
QT_MOC_LITERAL(14, 155, 3), // "url"
QT_MOC_LITERAL(15, 159, 11), // "SendMessage"
QT_MOC_LITERAL(16, 171, 7), // "message"
QT_MOC_LITERAL(17, 179, 10), // "Disconnect"
QT_MOC_LITERAL(18, 190, 11), // "OnConnected"
QT_MOC_LITERAL(19, 202, 14), // "OnDisconnected"
QT_MOC_LITERAL(20, 217, 7), // "OnError"
QT_MOC_LITERAL(21, 225, 21), // "OnTextMessageReceived"
QT_MOC_LITERAL(22, 247, 9) // "DoConnect"

    },
    "OCTClient\0Connected\0\0bConnected\0"
    "Disconnected\0ScanRequested\0b2ndAngle\0"
    "Error\0error_msg\0ConnectRequested\0"
    "DisconnectRequested\0TextMessageRequested\0"
    "msg\0Connect\0url\0SendMessage\0message\0"
    "Disconnect\0OnConnected\0OnDisconnected\0"
    "OnError\0OnTextMessageReceived\0DoConnect"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_OCTClient[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      18,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       9,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,  104,    2, 0x06 /* Public */,
       1,    0,  107,    2, 0x26 /* Public | MethodCloned */,
       4,    0,  108,    2, 0x06 /* Public */,
       5,    1,  109,    2, 0x06 /* Public */,
       5,    0,  112,    2, 0x26 /* Public | MethodCloned */,
       7,    1,  113,    2, 0x06 /* Public */,
       9,    0,  116,    2, 0x06 /* Public */,
      10,    0,  117,    2, 0x06 /* Public */,
      11,    1,  118,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      13,    1,  121,    2, 0x0a /* Public */,
      13,    0,  124,    2, 0x2a /* Public | MethodCloned */,
      15,    1,  125,    2, 0x0a /* Public */,
      17,    0,  128,    2, 0x0a /* Public */,
      18,    0,  129,    2, 0x0a /* Public */,
      19,    0,  130,    2, 0x0a /* Public */,
      20,    0,  131,    2, 0x0a /* Public */,
      21,    1,  132,    2, 0x0a /* Public */,
      22,    0,  135,    2, 0x09 /* Protected */,

 // signals: parameters
    QMetaType::Void, QMetaType::Bool,    3,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,    6,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,    8,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   12,

 // slots: parameters
    QMetaType::Void, QMetaType::QString,   14,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   16,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   16,
    QMetaType::Void,

       0        // eod
};

void OCTClient::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<OCTClient *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->Connected((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 1: _t->Connected(); break;
        case 2: _t->Disconnected(); break;
        case 3: _t->ScanRequested((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 4: _t->ScanRequested(); break;
        case 5: _t->Error((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 6: _t->ConnectRequested(); break;
        case 7: _t->DisconnectRequested(); break;
        case 8: _t->TextMessageRequested((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 9: _t->Connect((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 10: _t->Connect(); break;
        case 11: _t->SendMessage((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 12: _t->Disconnect(); break;
        case 13: _t->OnConnected(); break;
        case 14: _t->OnDisconnected(); break;
        case 15: _t->OnError(); break;
        case 16: _t->OnTextMessageReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 17: _t->DoConnect(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (OCTClient::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&OCTClient::Connected)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (OCTClient::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&OCTClient::Disconnected)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (OCTClient::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&OCTClient::ScanRequested)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (OCTClient::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&OCTClient::Error)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (OCTClient::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&OCTClient::ConnectRequested)) {
                *result = 6;
                return;
            }
        }
        {
            using _t = void (OCTClient::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&OCTClient::DisconnectRequested)) {
                *result = 7;
                return;
            }
        }
        {
            using _t = void (OCTClient::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&OCTClient::TextMessageRequested)) {
                *result = 8;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject OCTClient::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_OCTClient.data,
    qt_meta_data_OCTClient,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *OCTClient::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *OCTClient::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_OCTClient.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int OCTClient::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 18)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 18;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 18)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 18;
    }
    return _id;
}

// SIGNAL 0
void OCTClient::Connected(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 2
void OCTClient::Disconnected()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void OCTClient::ScanRequested(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 5
void OCTClient::Error(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}

// SIGNAL 6
void OCTClient::ConnectRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}

// SIGNAL 7
void OCTClient::DisconnectRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 7, nullptr);
}

// SIGNAL 8
void OCTClient::TextMessageRequested(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 8, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
