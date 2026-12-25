#include "BridgeProjectController.h"

#include <QFileInfo>
#include <QJsonDocument>
#include <QMetaType>

#include <utility>
#include <vector>

namespace Bridge
{
    namespace
    {
        Project defaultProject()
        {
            // Same baseline as bridge-preprocess/BeamParameterPanel::initialProject().
            Project p;
            p.spans_m = {10.0};
            p.supports = {{0.0, SupportType::Roller}, {10.0, SupportType::Roller}};
            p.n_elem_per_m = 1.0;
            p.material.E_GPa = 30.0;
            p.material.rho_kg_m3 = 0.0;
            p.material.allowStress_MPa = 0.0;
            p.section.type = SectionType::Rect;
            p.section.b_m = 0.3;
            p.section.h_m = 0.6;
            p.hasSection = true;
            p.g_m_s2 = 9.81;
            p.allowDeflectionRatio = 0.0;

            BasicLoadCase point;
            point.name = "P";
            point.point = {{5.0, 100.0}};
            BasicLoadCase uniform;
            uniform.name = "Q";
            uniform.udl = {{0.0, 10.0, 20.0}};
            p.basicCases = {point, uniform};
            return p;
        }

        QString firstCaseName(const Project& p)
        {
            if (!p.basicCases.empty()) return QString::fromStdString(p.basicCases.front().name);
            if (!p.combineCases.empty()) return QString::fromStdString(p.combineCases.front().name);
            return QString();
        }
    }

    BridgeProjectController::BridgeProjectController(QObject* parent)
        : QObject(parent)
    {
        qRegisterMetaType<Bridge::Project>("Bridge::Project");
        project_ = defaultProject();
        caseName_ = firstCaseName(project_);
    }

    QString BridgeProjectController::windowTitle() const
    {
        const QString name = filePath_.isEmpty()
                                 ? QStringLiteral("未命名工程")
                                 : QFileInfo(filePath_).fileName();
        return (dirty_ ? QStringLiteral("*") : QString()) + name + QStringLiteral(" - BridgeCAE");
    }

    bool BridgeProjectController::activeCaseExists() const
    {
        if (caseName_.isEmpty()) return false;
        const std::string target = caseName_.toStdString();
        for (const auto& c : project_.basicCases)
            if (c.name == target) return true;
        for (const auto& c : project_.combineCases)
            if (c.name == target) return true;
        return false;
    }

    QString BridgeProjectController::modelVersion() const
    {
        return QString::fromStdString(BridgeModelIO::modelVersion(project_));
    }

    QString BridgeProjectController::caseKey(const QString& caseName) const
    {
        return QString::fromStdString(BridgeModelIO::caseKey(project_, caseName.toStdString()));
    }

    bool BridgeProjectController::canExportResult() const
    {
        return hasResult_ && activeCaseExists() &&
               resultCaseKey_ == caseKey(caseName_);
    }

    void BridgeProjectController::setMetaValue(const QString& key, const QJsonValue& value)
    {
        meta_.insert(key, value);
        setDirty(true);
    }

    bool BridgeProjectController::newProject()
    {
        project_ = defaultProject();
        meta_ = QJsonObject();
        caseName_ = firstCaseName(project_);
        setFilePath(QString());
        setDirty(true);
        invalidateResult();
        emit projectChanged(project_);
        emit activeCaseChanged(caseName_);
        emit statusMessage(QStringLiteral("已新建工程（V-001 简支梁基线）"));
        return true;
    }

    bool BridgeProjectController::open(const QString& path)
    {
        if (path.trimmed().isEmpty())
        {
            emit errorOccurred(QStringLiteral("打开失败：文件路径为空"));
            return false;
        }
        Project temp;
        std::string metaJson;
        std::vector<std::string> warnings;
        const IoResult r = BridgeModelIO::readFile(
            path.toStdString(), temp, &metaJson, &warnings);
        if (!r.ok())
        {
            // Current project, file path and dirty state remain untouched.
            emit errorOccurred(QStringLiteral("打开工程失败：") + formatIssues(r));
            return false;
        }

        project_ = std::move(temp);
        loadMeta(metaJson);
        caseName_ = firstCaseName(project_);
        setFilePath(path);
        setDirty(false);
        invalidateResult();
        emit projectChanged(project_);
        emit activeCaseChanged(caseName_);
        QString msg = QStringLiteral("已打开工程：%1（工况 %2）").arg(path, caseName_);
        for (const auto& w : warnings)
            msg += QStringLiteral("；提示：") + QString::fromStdString(w);
        emit statusMessage(msg);
        return true;
    }

    bool BridgeProjectController::save()
    {
        if (filePath_.isEmpty())
        {
            emit errorOccurred(QStringLiteral("保存失败：尚未指定文件路径，请使用“另存为”"));
            return false;
        }
        return saveAs(filePath_);
    }

    bool BridgeProjectController::saveAs(const QString& path)
    {
        if (path.trimmed().isEmpty())
        {
            emit errorOccurred(QStringLiteral("另存为失败：文件路径为空"));
            return false;
        }
        const IoResult r = BridgeModelIO::writeFile(
            path.toStdString(), project_, metaJson().toStdString());
        if (!r.ok())
        {
            emit errorOccurred(QStringLiteral("保存工程失败：") + formatIssues(r));
            return false;
        }
        setFilePath(path);
        setDirty(false);
        emit statusMessage(QStringLiteral("工程已保存：%1").arg(path));
        return true;
    }

    bool BridgeProjectController::applyProject(const Project& next, const QString& caseName)
    {
        const IoResult r = BridgeModelIO::validateText(
            BridgeModelIO::toJson(next, metaJson()));
        if (!r.ok())
        {
            emit errorOccurred(QStringLiteral("参数应用失败，已保留原工程：") + formatIssues(r));
            return false;
        }
        project_ = next;
        caseName_ = caseName;
        setDirty(true);
        invalidateResult();
        emit projectChanged(project_);
        emit activeCaseChanged(caseName_);
        emit statusMessage(QStringLiteral("参数已应用，旧结果已失效，请重新计算"));
        return true;
    }

    void BridgeProjectController::markResultValid(const QString& caseName)
    {
        caseName_ = caseName;
        resultCaseKey_ = caseKey(caseName);
        hasResult_ = !resultCaseKey_.isEmpty() && activeCaseExists();
        emit activeCaseChanged(caseName_);
    }

    void BridgeProjectController::invalidateResult(const QString& reason)
    {
        hasResult_ = false;
        resultCaseKey_.clear();
        emit resultInvalidated(reason);
    }

    void BridgeProjectController::setFilePath(const QString& path)
    {
        if (filePath_ == path) return;
        filePath_ = path;
        emit filePathChanged(path);
        emit windowTitleChanged(windowTitle());
    }

    void BridgeProjectController::setDirty(bool dirty)
    {
        if (dirty_ == dirty) return;
        dirty_ = dirty;
        emit dirtyChanged(dirty);
        emit windowTitleChanged(windowTitle());
    }

    QString BridgeProjectController::metaJson() const
    {
        if (meta_.isEmpty()) return QStringLiteral("{}");
        return QString::fromUtf8(QJsonDocument(meta_).toJson(QJsonDocument::Compact));
    }

    void BridgeProjectController::loadMeta(const QString& json)
    {
        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8(), &err);
        meta_ = (err.error == QJsonParseError::NoError && doc.isObject())
                    ? doc.object() : QJsonObject();
    }

    QString BridgeProjectController::formatIssues(const IoResult& result)
    {
        QString msg;
        for (const auto& issue : result.issues)
        {
            if (!msg.isEmpty()) msg += QStringLiteral("；");
            msg += QString::fromStdString(issue.toString());
        }
        return msg;
    }
}
