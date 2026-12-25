// Qt adapter for BridgeModelIO (integration role: Ding Jianjie).
// Used by the main window file actions (Li Yan, ui role): New / Open / Save / Save As.
// Keeps one authoritative Bridge::Project, preserves meta as QJsonObject and
// invalidates stale solve results (E007) whenever the project or case changes.
#ifndef BRIDGE_PROJECT_IO_BRIDGEPROJECTCONTROLLER_H
#define BRIDGE_PROJECT_IO_BRIDGEPROJECTCONTROLLER_H

#include "BridgeModelIO.h"

#include <QJsonObject>
#include <QJsonValue>
#include <QObject>
#include <QString>

namespace Bridge
{
    class BridgeProjectController : public QObject
    {
        Q_OBJECT

    public:
        explicit BridgeProjectController(QObject* parent = nullptr);

        const Project& project() const { return project_; }
        QString filePath() const { return filePath_; }
        QString windowTitle() const;
        bool isDirty() const { return dirty_; }
        bool activeCaseExists() const;

        QString activeCaseName() const { return caseName_; }
        QString modelVersion() const;
        QString caseKey(const QString& caseName) const;
        bool canExportResult() const;

        QJsonObject meta() const { return meta_; }
        void setMetaValue(const QString& key, const QJsonValue& value);

    public slots:
        // Reset to the V-001 demo baseline; never writes to disk.
        bool newProject();
        // Read into a temporary Project; on failure current project is untouched.
        bool open(const QString& path);
        bool save();
        bool saveAs(const QString& path);
        // Apply an edited temporary Project from the property panel; invalid on error.
        bool applyProject(const Project& next, const QString& caseName);

        // Call after a successful solve to authorize result view / CSV export.
        void markResultValid(const QString& caseName);
        void invalidateResult(const QString& reason =
                                  QStringLiteral("工程或工况已变更，旧结果过期，请重新计算 (E007)"));

    signals:
        void projectChanged(const Bridge::Project& project);
        void filePathChanged(const QString& path);
        void windowTitleChanged(const QString& title);
        void dirtyChanged(bool dirty);
        void activeCaseChanged(const QString& caseName);
        void resultInvalidated(const QString& reason);
        void errorOccurred(const QString& message);
        void statusMessage(const QString& message);

    private:
        void setFilePath(const QString& path);
        void setDirty(bool dirty);
        QString metaJson() const;
        void loadMeta(const QString& json);
        static QString formatIssues(const IoResult& result);

        Project project_;
        QJsonObject meta_;
        QString filePath_;
        QString caseName_;
        QString resultCaseKey_;
        bool dirty_ = false;
        bool hasResult_ = false;
    };
}

Q_DECLARE_METATYPE(Bridge::Project)

#endif
