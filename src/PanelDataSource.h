/// @file PanelDataSource.h
/// Declares the source-selection panel that turns camera and External Trigger checkbox changes
/// into Qt signals consumed by the currently selected `DataSource` worker object.
#ifndef PanelDataSource_H
#define PanelDataSource_H

// Provide the QWidget-derived frame base and Qt signal/slot infrastructure.
#include <QFrame>

namespace Ui {
/// Qt Designer-generated widget tree owned by `PanelDataSource`.
class PanelDataSource;
}

/// Forward declaration of the acquisition base whose state populates the controls.
class DataSource;

/// Presents source/channel selections and forwards changes to the active `DataSource`.
/// @note When the source lives on another thread, the default Qt connection queues these
/// signals; the visible checkbox can therefore briefly lead the source's stored value.
class PanelDataSource : public QFrame
{
    Q_OBJECT

public:
    /// Builds the Designer UI, restores the saved source choice, and connects checkbox signals.
    /// @param parent Optional Qt widget parent.
    explicit PanelDataSource(QWidget *parent = 0);
    /// Persists the selected source index and deletes the Designer-generated UI object.
    ~PanelDataSource() override;

    /// Returns the display name used to construct or select the active source.
    QString GetCurrentSource();

    /// Refreshes channel and trigger controls from the selected source without re-emitting them.
    void UpdateCameraSettings(DataSource* source);

signals:
    /// Announces a new source display name from the combo box.
    void SourceChanged(const QString& source_name);
    /// Announces whether hardware source/channel 0 should be active.
    void Source0Activated(bool bActivated);
    /// Announces whether hardware source/channel 1 should be active.
    void Source1Activated(bool bActivated);
    /// Forwards the user-selected external-trigger state to the active source.
    void ExternalTriggerChanged(bool bFlag);
    /// Announces whether dual-source processing should emit combined output only.
    void OutputCombinedChanged(bool bCombinedOnly);

private:
    Ui::PanelDataSource *ui; // Owns all widgets generated from `PanelDataSource.ui`.
};

#endif // PanelDataSource_H: prevent duplicate panel declarations.
