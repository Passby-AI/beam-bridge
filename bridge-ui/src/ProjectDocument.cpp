#include "ProjectDocument.h"

#include <QDate>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <cmath>

namespace BridgeUI {

double ProjectSummary::totalLengthM() const
{
    double sum = 0.0;
    for (double span : spansM) {
        sum += span;
    }
    return sum;
}

QString ProjectDocument::displayName() const
{
    if (!m_open) {
        return QString();
    }
    if (!m_filePath.isEmpty()) {
        QString fileName = QFileInfo(m_filePath).fileName();
        const QString suffix = QStringLiteral(".bridge.json");
        if (fileName.endsWith(suffix, Qt::CaseInsensitive) && fileName.size() > suffix.size()) {
            return fileName.left(fileName.size() - suffix.size());
        }
        return fileName;
    }
    const QString title = m_root.value(QStringLiteral("meta"))
                              .toObject()
                              .value(QStringLiteral("title"))
                              .toString()
                              .trimmed();
    return title.isEmpty() ? QStringLiteral("未命名梁桥工程") : title;
}

ProjectSummary ProjectDocument::summary() const
{
    ProjectSummary s;
    s.isOpen = m_open;
    s.isModified = m_modified;
    s.modelVersion = m_modelVersion;
    s.resultValid = m_resultValid;
    s.filePath = m_filePath;
    s.displayName = displayName();

    if (!m_open) {
        return s;
    }

    s.schema = m_root.value(QStringLiteral("schema")).toString(QString::fromLatin1(kSupportedSchema));

    const QJsonObject meta = m_root.value(QStringLiteral("meta")).toObject();
    s.props.title = meta.value(QStringLiteral("title")).toString(s.displayName);
    s.props.note = meta.value(QStringLiteral("note")).toString();

    const QJsonArray spansArr = m_root.value(QStringLiteral("spans_m")).toArray();
    for (const QJsonValue& v : spansArr) {
        s.spansM.push_back(v.toDouble());
    }
    s.props.primarySpanM = s.spansM.isEmpty() ? 0.0 : s.spansM.first();
    s.props.nElemPerM = m_root.value(QStringLiteral("n_elem_per_m")).toDouble(1.0);

    const QJsonObject mat = m_root.value(QStringLiteral("material")).toObject();
    s.props.modulusGPa = mat.value(QStringLiteral("E_GPa")).toDouble(30.0);
    s.props.densityKgM3 = mat.value(QStringLiteral("rho_kg_m3")).toDouble(2500.0);
    s.props.allowStressMPa = mat.value(QStringLiteral("allowStress_MPa")).toDouble(0.0);

    const QJsonObject sec = m_root.value(QStringLiteral("section")).toObject();
    s.props.sectionType = sec.value(QStringLiteral("type")).toString(QStringLiteral("Rect"));
    s.props.widthM = sec.value(QStringLiteral("b_m")).toDouble(0.3);
    s.props.heightM = sec.value(QStringLiteral("h_m")).toDouble(0.6);

    const QJsonArray supportsArr = m_root.value(QStringLiteral("supports")).toArray();
    for (const QJsonValue& v : supportsArr) {
        const QJsonObject supObj = v.toObject();
        SupportSummary sup;
        sup.xM = supObj.value(QStringLiteral("x_m")).toDouble();
        sup.type = supObj.value(QStringLiteral("type")).toString(QStringLiteral("Roller"));
        s.supports.push_back(sup);
    }

    const QJsonArray basicArr = m_root.value(QStringLiteral("basicCases")).toArray();
    for (const QJsonValue& v : basicArr) {
        const QString name = v.toObject().value(QStringLiteral("name")).toString();
        if (!name.isEmpty()) {
            s.basicCaseNames.push_back(name);
        }
    }

    const QJsonArray combineArr = m_root.value(QStringLiteral("combineCases")).toArray();
    for (const QJsonValue& v : combineArr) {
        const QString name = v.toObject().value(QStringLiteral("name")).toString();
        if (!name.isEmpty()) {
            s.combineCaseNames.push_back(name);
        }
    }

    return s;
}

QJsonObject ProjectDocument::buildDefaultJson(const QString& title)
{
    QJsonObject meta;
    meta.insert(QStringLiteral("title"), title.trimmed().isEmpty() ? QStringLiteral("未命名梁桥工程") : title.trimmed());
    meta.insert(QStringLiteral("created"), QDate::currentDate().toString(Qt::ISODate));
    meta.insert(QStringLiteral("note"), QStringLiteral("默认 10 m 简支梁模板（与 V-001 基准参数一致）"));

    QJsonArray spans;
    spans.append(10.0);

    QJsonArray supports;
    QJsonObject supLeft;
    supLeft.insert(QStringLiteral("x_m"), 0.0);
    supLeft.insert(QStringLiteral("type"), QStringLiteral("Roller"));
    QJsonObject supRight;
    supRight.insert(QStringLiteral("x_m"), 10.0);
    supRight.insert(QStringLiteral("type"), QStringLiteral("Roller"));
    supports.append(supLeft);
    supports.append(supRight);

    QJsonObject material;
    material.insert(QStringLiteral("E_GPa"), 30.0);
    material.insert(QStringLiteral("rho_kg_m3"), 2500.0);
    material.insert(QStringLiteral("allowStress_MPa"), 0.0);

    QJsonObject section;
    section.insert(QStringLiteral("type"), QStringLiteral("Rect"));
    section.insert(QStringLiteral("b_m"), 0.3);
    section.insert(QStringLiteral("h_m"), 0.6);

    QJsonObject udlQ;
    udlQ.insert(QStringLiteral("x1_m"), 0.0);
    udlQ.insert(QStringLiteral("x2_m"), 10.0);
    udlQ.insert(QStringLiteral("q_kN_per_m"), 20.0);
    QJsonArray udlArr;
    udlArr.append(udlQ);

    QJsonObject caseQ;
    caseQ.insert(QStringLiteral("name"), QStringLiteral("Q"));
    caseQ.insert(QStringLiteral("point"), QJsonArray());
    caseQ.insert(QStringLiteral("udl"), udlArr);
    caseQ.insert(QStringLiteral("selfWeight"), false);

    QJsonArray basicCases;
    basicCases.append(caseQ);

    QJsonObject root;
    root.insert(QStringLiteral("schema"), QString::fromLatin1(kSupportedSchema));
    root.insert(QStringLiteral("meta"), meta);
    root.insert(QStringLiteral("spans_m"), spans);
    root.insert(QStringLiteral("supports"), supports);
    root.insert(QStringLiteral("n_elem_per_m"), 1.0);
    root.insert(QStringLiteral("material"), material);
    root.insert(QStringLiteral("section"), section);
    root.insert(QStringLiteral("g_m_s2"), 9.81);
    root.insert(QStringLiteral("allowDeflectionRatio"), 0.0);
    root.insert(QStringLiteral("basicCases"), basicCases);
    root.insert(QStringLiteral("combineCases"), QJsonArray());
    return root;
}

bool ProjectDocument::validateLoadedJson(const QJsonObject& obj, QString* errorMessage)
{
    const QString schema = obj.value(QStringLiteral("schema")).toString();
    if (schema != QString::fromLatin1(kSupportedSchema)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E006] 不支持的工程文件版本 schema=\"%1\"，当前仅支持 \"%2\"。")
                                .arg(schema, QString::fromLatin1(kSupportedSchema));
        }
        return false;
    }

    if (!obj.contains(QStringLiteral("spans_m")) || !obj.value(QStringLiteral("spans_m")).isArray()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E006] 工程文件缺少有效的跨径数组 spans_m。");
        }
        return false;
    }

    const QJsonArray spans = obj.value(QStringLiteral("spans_m")).toArray();
    if (spans.isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E006] 工程文件跨径数组 spans_m 为空。");
        }
        return false;
    }
    for (const QJsonValue& v : spans) {
        if (!v.isDouble() || !std::isfinite(v.toDouble()) || v.toDouble() <= 0.0) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("[E006] 工程文件包含非法跨径值（须为正有限实数）。");
            }
            return false;
        }
    }

    return true;
}

void ProjectDocument::createNew(const QString& title)
{
    m_root = buildDefaultJson(title);
    m_filePath.clear();
    m_open = true;
    m_modified = false;
    m_modelVersion = 1;
    m_resultValid = false;
}

bool ProjectDocument::loadFromFile(const QString& filePath, QString* errorMessage)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E006] 无法读取工程文件 \"%1\"：%2")
                                .arg(filePath, file.errorString());
        }
        return false;
    }

    const QByteArray bytes = file.readAll();
    file.close();

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E006] JSON 解析失败（偏移 %1）：%2")
                                .arg(parseError.offset)
                                .arg(parseError.errorString());
        }
        return false;
    }

    const QJsonObject candidate = doc.object();
    if (!validateLoadedJson(candidate, errorMessage)) {
        return false;
    }

    // 校验通过后再替换当前工程，确保导入失败时保留原工程。
    m_root = candidate;
    m_filePath = filePath;
    m_open = true;
    m_modified = false;
    m_modelVersion = 1;
    m_resultValid = false;
    return true;
}

bool ProjectDocument::saveToFile(const QString& filePath, QString* errorMessage)
{
    if (!m_open) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E001] 当前无打开工程，无法保存。");
        }
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E006] 无法写入工程文件 \"%1\"：%2")
                                .arg(filePath, file.errorString());
        }
        return false;
    }

    const QJsonDocument doc(m_root);
    const QByteArray payload = doc.toJson(QJsonDocument::Indented);
    if (file.write(payload) != payload.size()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E006] 写入工程文件不完整：%1").arg(file.errorString());
        }
        file.close();
        return false;
    }

    file.close();
    m_filePath = filePath;
    m_modified = false;
    return true;
}

bool ProjectDocument::applyBasicProperties(const BasicProperties& props, QString* errorMessage)
{
    if (!m_open) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E001] 当前无打开工程，无法应用参数。");
        }
        return false;
    }
    if (!std::isfinite(props.primarySpanM) || props.primarySpanM <= 0.0) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E002] 首跨长度必须大于 0 m。");
        }
        return false;
    }
    if (!std::isfinite(props.nElemPerM) || props.nElemPerM <= 0.0) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E002] 每米目标单元数必须大于 0。");
        }
        return false;
    }
    if (!std::isfinite(props.modulusGPa) || props.modulusGPa <= 0.0) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E002] 弹性模量 E 必须大于 0 GPa。");
        }
        return false;
    }
    if (!std::isfinite(props.densityKgM3) || props.densityKgM3 < 0.0) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E002] 材料密度 ρ 不能为负数。");
        }
        return false;
    }
    if (!std::isfinite(props.allowStressMPa) || props.allowStressMPa < 0.0) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("[E002] 容许应力不能为负数（0 表示未设限值）。");
        }
        return false;
    }
    if (props.sectionType == QStringLiteral("Rect")) {
        if (!std::isfinite(props.widthM) || props.widthM <= 0.0 ||
            !std::isfinite(props.heightM) || props.heightM <= 0.0) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("[E002] 矩形截面宽 b 和高 h 必须大于 0 m。");
            }
            return false;
        }
    }

    // 在临时副本上修改，确保原子提交。
    QJsonObject nextRoot = m_root;

    QJsonObject meta = nextRoot.value(QStringLiteral("meta")).toObject();
    const QString trimmedTitle = props.title.trimmed();
    if (!trimmedTitle.isEmpty()) {
        meta.insert(QStringLiteral("title"), trimmedTitle);
    }
    meta.insert(QStringLiteral("note"), props.note.trimmed());
    nextRoot.insert(QStringLiteral("meta"), meta);

    QJsonArray spans = nextRoot.value(QStringLiteral("spans_m")).toArray();
    const double oldFirstSpan = spans.isEmpty() ? 0.0 : spans.first().toDouble();
    if (spans.isEmpty()) {
        spans.append(props.primarySpanM);
    } else {
        spans.replace(0, props.primarySpanM);
    }
    nextRoot.insert(QStringLiteral("spans_m"), spans);
    nextRoot.insert(QStringLiteral("n_elem_per_m"), props.nElemPerM);

    // 单跨简支梁跨径变化时，按 docs/Architecture.md 同步右支座与全跨均布/跨中集中荷载位置。
    if (spans.size() == 1 && oldFirstSpan > 0.0 && std::abs(oldFirstSpan - props.primarySpanM) > 1e-9) {
        QJsonArray supports = nextRoot.value(QStringLiteral("supports")).toArray();
        for (int i = 0; i < supports.size(); ++i) {
            QJsonObject sup = supports.at(i).toObject();
            if (std::abs(sup.value(QStringLiteral("x_m")).toDouble() - oldFirstSpan) < 1e-6) {
                sup.insert(QStringLiteral("x_m"), props.primarySpanM);
                supports.replace(i, sup);
            }
        }
        nextRoot.insert(QStringLiteral("supports"), supports);

        QJsonArray basicCases = nextRoot.value(QStringLiteral("basicCases")).toArray();
        for (int i = 0; i < basicCases.size(); ++i) {
            QJsonObject bc = basicCases.at(i).toObject();
            QJsonArray udls = bc.value(QStringLiteral("udl")).toArray();
            for (int j = 0; j < udls.size(); ++j) {
                QJsonObject udl = udls.at(j).toObject();
                if (std::abs(udl.value(QStringLiteral("x2_m")).toDouble() - oldFirstSpan) < 1e-6) {
                    udl.insert(QStringLiteral("x2_m"), props.primarySpanM);
                    udls.replace(j, udl);
                }
            }
            bc.insert(QStringLiteral("udl"), udls);

            QJsonArray points = bc.value(QStringLiteral("point")).toArray();
            for (int j = 0; j < points.size(); ++j) {
                QJsonObject pt = points.at(j).toObject();
                if (std::abs(pt.value(QStringLiteral("x_m")).toDouble() - oldFirstSpan * 0.5) < 1e-6) {
                    pt.insert(QStringLiteral("x_m"), props.primarySpanM * 0.5);
                    points.replace(j, pt);
                }
            }
            bc.insert(QStringLiteral("point"), points);
            basicCases.replace(i, bc);
        }
        nextRoot.insert(QStringLiteral("basicCases"), basicCases);
    }

    QJsonObject material = nextRoot.value(QStringLiteral("material")).toObject();
    material.insert(QStringLiteral("E_GPa"), props.modulusGPa);
    material.insert(QStringLiteral("rho_kg_m3"), props.densityKgM3);
    material.insert(QStringLiteral("allowStress_MPa"), props.allowStressMPa);
    nextRoot.insert(QStringLiteral("material"), material);

    QJsonObject section = nextRoot.value(QStringLiteral("section")).toObject();
    section.insert(QStringLiteral("type"), props.sectionType);
    if (props.sectionType == QStringLiteral("Rect")) {
        section.insert(QStringLiteral("b_m"), props.widthM);
        section.insert(QStringLiteral("h_m"), props.heightM);
    }
    nextRoot.insert(QStringLiteral("section"), section);

    m_root = nextRoot;
    m_modified = true;
    ++m_modelVersion;
    m_resultValid = false;
    return true;
}

void ProjectDocument::markModified()
{
    if (m_open) {
        m_modified = true;
        m_resultValid = false;
    }
}

void ProjectDocument::close()
{
    m_open = false;
    m_modified = false;
    m_modelVersion = 0;
    m_resultValid = false;
    m_filePath.clear();
    m_root = QJsonObject();
}

} // namespace BridgeUI
