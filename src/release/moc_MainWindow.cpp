/****************************************************************************
** Meta object code from reading C++ file 'MainWindow.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../MainWindow.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'MainWindow.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_MainWindow_t {
    QByteArrayData data[65];
    char stringdata0[890];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MainWindow_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MainWindow_t qt_meta_stringdata_MainWindow = {
    {
QT_MOC_LITERAL(0, 0, 10), // "MainWindow"
QT_MOC_LITERAL(1, 11, 14), // "SliceRequested"
QT_MOC_LITERAL(2, 26, 0), // ""
QT_MOC_LITERAL(3, 27, 6), // "nPlane"
QT_MOC_LITERAL(4, 34, 12), // "nSliceNumber"
QT_MOC_LITERAL(5, 47, 18), // "TurnOnSLDRequested"
QT_MOC_LITERAL(6, 66, 3), // "bOn"
QT_MOC_LITERAL(7, 70, 21), // "Request3DFocusFinding"
QT_MOC_LITERAL(8, 92, 8), // "filename"
QT_MOC_LITERAL(9, 101, 10), // "OnSettings"
QT_MOC_LITERAL(10, 112, 10), // "OnScanMode"
QT_MOC_LITERAL(11, 123, 8), // "QAction*"
QT_MOC_LITERAL(12, 132, 3), // "act"
QT_MOC_LITERAL(13, 136, 11), // "OnViewPlane"
QT_MOC_LITERAL(14, 148, 6), // "OnScan"
QT_MOC_LITERAL(15, 155, 17), // "autoRecordToCache"
QT_MOC_LITERAL(16, 173, 8), // "OnRecord"
QT_MOC_LITERAL(17, 182, 12), // "bManualStart"
QT_MOC_LITERAL(18, 195, 12), // "OnAutoRecord"
QT_MOC_LITERAL(19, 208, 6), // "OnStop"
QT_MOC_LITERAL(20, 215, 7), // "bManual"
QT_MOC_LITERAL(21, 223, 11), // "OnReference"
QT_MOC_LITERAL(22, 235, 7), // "OnFocus"
QT_MOC_LITERAL(23, 243, 18), // "OnDepthMeasurement"
QT_MOC_LITERAL(24, 262, 7), // "OnError"
QT_MOC_LITERAL(25, 270, 3), // "msg"
QT_MOC_LITERAL(26, 274, 17), // "OnRecorderStopped"
QT_MOC_LITERAL(27, 292, 13), // "On3DDataSaved"
QT_MOC_LITERAL(28, 306, 13), // "On2DMapsSaved"
QT_MOC_LITERAL(29, 320, 9), // "filenames"
QT_MOC_LITERAL(30, 330, 14), // "OnRawDataSaved"
QT_MOC_LITERAL(31, 345, 22), // "OnCompressedNiftiReady"
QT_MOC_LITERAL(32, 368, 7), // "rawData"
QT_MOC_LITERAL(33, 376, 18), // "OnCompressionError"
QT_MOC_LITERAL(34, 395, 7), // "message"
QT_MOC_LITERAL(35, 403, 20), // "OnCheckboxShow1DView"
QT_MOC_LITERAL(36, 424, 5), // "bShow"
QT_MOC_LITERAL(37, 430, 21), // "OnCheckboxShowMapView"
QT_MOC_LITERAL(38, 452, 19), // "OnCheckboxNoPreview"
QT_MOC_LITERAL(39, 472, 10), // "bNoPreview"
QT_MOC_LITERAL(40, 483, 25), // "OnImageWindowRangeChanged"
QT_MOC_LITERAL(41, 509, 4), // "dMin"
QT_MOC_LITERAL(42, 514, 4), // "dMax"
QT_MOC_LITERAL(43, 519, 17), // "OnEditWindowLevel"
QT_MOC_LITERAL(44, 537, 15), // "OnConnectServer"
QT_MOC_LITERAL(45, 553, 18), // "OnDisconnectServer"
QT_MOC_LITERAL(46, 572, 14), // "OnConnectError"
QT_MOC_LITERAL(47, 587, 19), // "OnConnectFileServer"
QT_MOC_LITERAL(48, 607, 22), // "OnDisconnectFileServer"
QT_MOC_LITERAL(49, 630, 27), // "OnDataSourceMaxFrameReached"
QT_MOC_LITERAL(50, 658, 12), // "StopRecorder"
QT_MOC_LITERAL(51, 671, 14), // "StopDataSource"
QT_MOC_LITERAL(52, 686, 6), // "OnIdle"
QT_MOC_LITERAL(53, 693, 16), // "OnSettingChanged"
QT_MOC_LITERAL(54, 710, 4), // "name"
QT_MOC_LITERAL(55, 715, 16), // "Update3DControls"
QT_MOC_LITERAL(56, 732, 20), // "OnSliceNumberChanged"
QT_MOC_LITERAL(57, 753, 6), // "nSlice"
QT_MOC_LITERAL(58, 760, 19), // "OnDataSourceChanged"
QT_MOC_LITERAL(59, 780, 19), // "OnDataSourceStopped"
QT_MOC_LITERAL(60, 800, 17), // "ResetScanningFlag"
QT_MOC_LITERAL(61, 818, 20), // "ResetFileNumberCount"
QT_MOC_LITERAL(62, 839, 25), // "OnScanRequestedFromClient"
QT_MOC_LITERAL(63, 865, 9), // "b2ndAngle"
QT_MOC_LITERAL(64, 875, 14) // "RepeatLastScan"

    },
    "MainWindow\0SliceRequested\0\0nPlane\0"
    "nSliceNumber\0TurnOnSLDRequested\0bOn\0"
    "Request3DFocusFinding\0filename\0"
    "OnSettings\0OnScanMode\0QAction*\0act\0"
    "OnViewPlane\0OnScan\0autoRecordToCache\0"
    "OnRecord\0bManualStart\0OnAutoRecord\0"
    "OnStop\0bManual\0OnReference\0OnFocus\0"
    "OnDepthMeasurement\0OnError\0msg\0"
    "OnRecorderStopped\0On3DDataSaved\0"
    "On2DMapsSaved\0filenames\0OnRawDataSaved\0"
    "OnCompressedNiftiReady\0rawData\0"
    "OnCompressionError\0message\0"
    "OnCheckboxShow1DView\0bShow\0"
    "OnCheckboxShowMapView\0OnCheckboxNoPreview\0"
    "bNoPreview\0OnImageWindowRangeChanged\0"
    "dMin\0dMax\0OnEditWindowLevel\0OnConnectServer\0"
    "OnDisconnectServer\0OnConnectError\0"
    "OnConnectFileServer\0OnDisconnectFileServer\0"
    "OnDataSourceMaxFrameReached\0StopRecorder\0"
    "StopDataSource\0OnIdle\0OnSettingChanged\0"
    "name\0Update3DControls\0OnSliceNumberChanged\0"
    "nSlice\0OnDataSourceChanged\0"
    "OnDataSourceStopped\0ResetScanningFlag\0"
    "ResetFileNumberCount\0OnScanRequestedFromClient\0"
    "b2ndAngle\0RepeatLastScan"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MainWindow[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      50,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,  264,    2, 0x06 /* Public */,
       5,    1,  269,    2, 0x06 /* Public */,
       7,    1,  272,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       9,    0,  275,    2, 0x0a /* Public */,
      10,    1,  276,    2, 0x0a /* Public */,
      13,    1,  279,    2, 0x0a /* Public */,
      14,    1,  282,    2, 0x0a /* Public */,
      14,    0,  285,    2, 0x2a /* Public | MethodCloned */,
      16,    1,  286,    2, 0x0a /* Public */,
      16,    0,  289,    2, 0x2a /* Public | MethodCloned */,
      18,    0,  290,    2, 0x0a /* Public */,
      19,    1,  291,    2, 0x0a /* Public */,
      19,    0,  294,    2, 0x2a /* Public | MethodCloned */,
      21,    0,  295,    2, 0x0a /* Public */,
      22,    0,  296,    2, 0x0a /* Public */,
      23,    0,  297,    2, 0x0a /* Public */,
      24,    1,  298,    2, 0x0a /* Public */,
      26,    0,  301,    2, 0x0a /* Public */,
      27,    1,  302,    2, 0x0a /* Public */,
      28,    1,  305,    2, 0x0a /* Public */,
      30,    1,  308,    2, 0x0a /* Public */,
      31,    2,  311,    2, 0x0a /* Public */,
      33,    1,  316,    2, 0x0a /* Public */,
      35,    1,  319,    2, 0x0a /* Public */,
      37,    1,  322,    2, 0x0a /* Public */,
      38,    1,  325,    2, 0x0a /* Public */,
      40,    2,  328,    2, 0x0a /* Public */,
      43,    0,  333,    2, 0x0a /* Public */,
      44,    0,  334,    2, 0x0a /* Public */,
      45,    0,  335,    2, 0x0a /* Public */,
      46,    1,  336,    2, 0x0a /* Public */,
      47,    0,  339,    2, 0x0a /* Public */,
      48,    0,  340,    2, 0x0a /* Public */,
      49,    0,  341,    2, 0x0a /* Public */,
      50,    1,  342,    2, 0x0a /* Public */,
      50,    0,  345,    2, 0x2a /* Public | MethodCloned */,
      51,    1,  346,    2, 0x0a /* Public */,
      51,    0,  349,    2, 0x2a /* Public | MethodCloned */,
      52,    0,  350,    2, 0x09 /* Protected */,
      53,    1,  351,    2, 0x09 /* Protected */,
      53,    0,  354,    2, 0x29 /* Protected | MethodCloned */,
      55,    0,  355,    2, 0x09 /* Protected */,
      56,    1,  356,    2, 0x09 /* Protected */,
      58,    1,  359,    2, 0x09 /* Protected */,
      59,    0,  362,    2, 0x09 /* Protected */,
      60,    0,  363,    2, 0x09 /* Protected */,
      61,    0,  364,    2, 0x09 /* Protected */,
      62,    1,  365,    2, 0x09 /* Protected */,
      62,    0,  368,    2, 0x29 /* Protected | MethodCloned */,
      64,    0,  369,    2, 0x09 /* Protected */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int, QMetaType::Int,    3,    4,
    QMetaType::Void, QMetaType::Bool,    6,
    QMetaType::Void, QMetaType::QString,    8,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 11,   12,
    QMetaType::Void, 0x80000000 | 11,   12,
    QMetaType::Void, QMetaType::Bool,   15,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,   17,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,   20,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   25,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,    8,
    QMetaType::Void, QMetaType::QStringList,   29,
    QMetaType::Void, QMetaType::QString,    8,
    QMetaType::Void, QMetaType::QString, QMetaType::Bool,    8,   32,
    QMetaType::Void, QMetaType::QString,   34,
    QMetaType::Void, QMetaType::Bool,   36,
    QMetaType::Void, QMetaType::Bool,   36,
    QMetaType::Void, QMetaType::Bool,   39,
    QMetaType::Void, QMetaType::Double, QMetaType::Double,   41,   42,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   25,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,   20,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,   20,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   54,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,   57,
    QMetaType::Void, QMetaType::QString,   54,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,   63,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void MainWindow::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<MainWindow *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->SliceRequested((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 1: _t->TurnOnSLDRequested((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 2: _t->Request3DFocusFinding((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 3: _t->OnSettings(); break;
        case 4: _t->OnScanMode((*reinterpret_cast< QAction*(*)>(_a[1]))); break;
        case 5: _t->OnViewPlane((*reinterpret_cast< QAction*(*)>(_a[1]))); break;
        case 6: _t->OnScan((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 7: _t->OnScan(); break;
        case 8: _t->OnRecord((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 9: _t->OnRecord(); break;
        case 10: _t->OnAutoRecord(); break;
        case 11: _t->OnStop((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 12: _t->OnStop(); break;
        case 13: _t->OnReference(); break;
        case 14: _t->OnFocus(); break;
        case 15: _t->OnDepthMeasurement(); break;
        case 16: _t->OnError((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 17: _t->OnRecorderStopped(); break;
        case 18: _t->On3DDataSaved((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 19: _t->On2DMapsSaved((*reinterpret_cast< const QStringList(*)>(_a[1]))); break;
        case 20: _t->OnRawDataSaved((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 21: _t->OnCompressedNiftiReady((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2]))); break;
        case 22: _t->OnCompressionError((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 23: _t->OnCheckboxShow1DView((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 24: _t->OnCheckboxShowMapView((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 25: _t->OnCheckboxNoPreview((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 26: _t->OnImageWindowRangeChanged((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2]))); break;
        case 27: _t->OnEditWindowLevel(); break;
        case 28: _t->OnConnectServer(); break;
        case 29: _t->OnDisconnectServer(); break;
        case 30: _t->OnConnectError((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 31: _t->OnConnectFileServer(); break;
        case 32: _t->OnDisconnectFileServer(); break;
        case 33: _t->OnDataSourceMaxFrameReached(); break;
        case 34: _t->StopRecorder((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 35: _t->StopRecorder(); break;
        case 36: _t->StopDataSource((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 37: _t->StopDataSource(); break;
        case 38: _t->OnIdle(); break;
        case 39: _t->OnSettingChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 40: _t->OnSettingChanged(); break;
        case 41: _t->Update3DControls(); break;
        case 42: _t->OnSliceNumberChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 43: _t->OnDataSourceChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 44: _t->OnDataSourceStopped(); break;
        case 45: _t->ResetScanningFlag(); break;
        case 46: _t->ResetFileNumberCount(); break;
        case 47: _t->OnScanRequestedFromClient((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 48: _t->OnScanRequestedFromClient(); break;
        case 49: _t->RepeatLastScan(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (MainWindow::*)(int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MainWindow::SliceRequested)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (MainWindow::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MainWindow::TurnOnSLDRequested)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (MainWindow::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MainWindow::Request3DFocusFinding)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject MainWindow::staticMetaObject = { {
    QMetaObject::SuperData::link<QMainWindow::staticMetaObject>(),
    qt_meta_stringdata_MainWindow.data,
    qt_meta_data_MainWindow,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *MainWindow::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MainWindow::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MainWindow.stringdata0))
        return static_cast<void*>(this);
    return QMainWindow::qt_metacast(_clname);
}

int MainWindow::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QMainWindow::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 50)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 50;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 50)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 50;
    }
    return _id;
}

// SIGNAL 0
void MainWindow::SliceRequested(int _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void MainWindow::TurnOnSLDRequested(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void MainWindow::Request3DFocusFinding(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
