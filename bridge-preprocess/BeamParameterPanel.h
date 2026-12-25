#pragma once

#include "BridgeTypes.h"

#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;

class BeamParameterPanel : public QWidget
{
    Q_OBJECT

public:
    explicit BeamParameterPanel(QWidget* parent = nullptr);
    static Bridge::Project initialProject();

signals:
    // The receiver owns the applied project. Connect on the GUI thread and copy it if needed.
    void parametersApplied(const Bridge::Project& project, const QString& caseName);

private:
    void apply();
    bool readPositive(QLineEdit* field, const QString& label, double& value);

    QLineEdit* span_;
    QLineEdit* modulus_;
    QLineEdit* width_;
    QLineEdit* height_;
    QComboBox* loadType_;
    QLineEdit* pointLoad_;
    QLineEdit* uniformLoad_;
    QLabel* status_;
};
