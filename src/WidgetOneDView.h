#ifndef WIDGETONEDVIEW_H
#define WIDGETONEDVIEW_H

#include <QFrame>

namespace Ui {
class WidgetOneDView;
}

class WidgetOneDView : public QFrame
{
    Q_OBJECT

public:
    explicit WidgetOneDView(QWidget *parent = 0);
    ~WidgetOneDView();

public slots:
    void SetData(const qint16* raw, const float* processed, int nsize, int frame_number);
    void Reset();
    void OnCheckBoxSpectrum(bool show);
    void OnCheckBoxProfile(bool show);
    void OnButtonSaveScreenshot();
    void SetDataInfo(const QVariantMap& info);
    void OnEditSpectralReturnPressed();
    void OnEditProcessedReturnPressed();

private:
    Ui::WidgetOneDView *ui;
    bool    m_bToResetScale;
    bool    m_bDualSource;
    QString m_sDirScreenshot;
};

#endif // WIDGETONEDVIEW_H
