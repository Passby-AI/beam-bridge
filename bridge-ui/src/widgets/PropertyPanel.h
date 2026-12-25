#ifndef BRIDGE_UI_PROPERTYPANEL_H
#define BRIDGE_UI_PROPERTYPANEL_H

#include "ProjectDocument.h"
#include <QWidget>

class QDoubleSpinBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;

namespace BridgeUI {

// 右侧属性栏：预留模型参数及属性编辑区域。
// 遵循“编辑使用临时副本，取消恢复原值，应用统一校验”的交互约定（见 docs/Interfaces.md）。
class PropertyPanel : public QWidget {
    Q_OBJECT

public:
    explicit PropertyPanel(QWidget* parent = nullptr);

    void loadFromSummary(const ProjectSummary& summary);
    void focusCategory(const QString& categoryKey);
    void showValidationMessage(const QString& message, bool isError);

    // 便于自动化测试或外部同步读取当前表单草稿。
    BasicProperties draftProperties() const;
    void setDraftProperties(const BasicProperties& props);
    void triggerApply();
    void triggerCancel();

signals:
    void applyRequested(const BridgeUI::BasicProperties& props);
    void editCancelled();

private slots:
    void onFieldEdited();
    void onApplyClicked();
    void onCancelClicked();

private:
    void refreshDerivedSectionInfo();
    void setEditingDirty(bool dirty);

    ProjectSummary m_currentSummary;
    bool m_loading = false;
    bool m_formDirty = false;

    QLabel* m_bannerLabel = nullptr;
    QLabel* m_validationLabel = nullptr;
    QScrollArea* m_scrollArea = nullptr;
    QWidget* m_formContainer = nullptr;

    QGroupBox* m_projectGroup = nullptr;
    QGroupBox* m_geomGroup = nullptr;
    QGroupBox* m_matSecGroup = nullptr;
    QGroupBox* m_reservedGroup = nullptr;

    QLineEdit* m_titleEdit = nullptr;
    QLineEdit* m_noteEdit = nullptr;

    QDoubleSpinBox* m_spanSpin = nullptr;
    QDoubleSpinBox* m_meshSpin = nullptr;
    QLabel* m_spanCountInfo = nullptr;

    QDoubleSpinBox* m_modulusSpin = nullptr;
    QDoubleSpinBox* m_densitySpin = nullptr;
    QDoubleSpinBox* m_allowStressSpin = nullptr;
    QDoubleSpinBox* m_widthSpin = nullptr;
    QDoubleSpinBox* m_heightSpin = nullptr;
    QLabel* m_derivedLabel = nullptr;

    QLabel* m_reservedInfoLabel = nullptr;

    QPushButton* m_applyButton = nullptr;
    QPushButton* m_cancelButton = nullptr;
};

} // namespace BridgeUI

#endif // BRIDGE_UI_PROPERTYPANEL_H
