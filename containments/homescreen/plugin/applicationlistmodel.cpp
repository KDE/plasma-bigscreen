/*
    SPDX-FileCopyrightText: 2014 Antonis Tsiapaliokas <antonis.tsiapaliokas@kde.org>
    SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Self
#include "applicationlistmodel.h"

// Qt
#include <QByteArray>
#include <QDateTime>
#include <QModelIndex>
#include <QProcess>
#include <QRegularExpression>

// KDE
#include <KApplicationTrader>
#include <KConfigGroup>
#include <KIO/ApplicationLauncherJob>
#include <KNotificationJobUiDelegate>
#include <KService>
#include <KServiceGroup>
#include <KSharedConfig>
#include <KShell>
#include <KSycoca>
#include <KSycocaEntry>
#include <PlasmaActivities/ResourceInstance>
#include <abstracttasksmodel.h>
#include <tasksmodel.h>

QStringList applicationsBlocklist()
{
    auto cfg = KSharedConfig::openConfig(QStringLiteral("applications-blocklistrc"));
    auto group = KConfigGroup(cfg, QStringLiteral("Applications"));

    return group.readEntry("blocklist", QStringList());
}

bool isApplicationBlocklisted(const KService::Ptr &service, const QStringList &blocklist)
{
    return service && blocklist.contains(service->desktopEntryName());
}

ApplicationListModel::ApplicationListModel(QObject *parent)
    : QAbstractListModel(parent)
{
    connect(KSycoca::self(), static_cast<void (KSycoca::*)()>(&KSycoca::databaseChanged), this, &ApplicationListModel::sycocaDbChanged);
    loadApplications();
}

ApplicationListModel::~ApplicationListModel() = default;

QHash<int, QByteArray> ApplicationListModel::roleNames() const
{
    QHash<int, QByteArray> roleNames;
    roleNames[ApplicationNameRole] = "ApplicationNameRole";
    roleNames[ApplicationCommentRole] = "ApplicationCommentRole";
    roleNames[ApplicationIconRole] = "ApplicationIconRole";
    roleNames[ApplicationCategoriesRole] = "ApplicationCategoriesRole";
    roleNames[ApplicationStorageIdRole] = "ApplicationStorageIdRole";
    roleNames[ApplicationEntryPathRole] = "ApplicationEntryPathRole";
    roleNames[ApplicationDesktopRole] = "ApplicationDesktopRole";
    roleNames[ApplicationStartupNotifyRole] = "ApplicationStartupNotifyRole";
    roleNames[ApplicationOriginalRowRole] = "ApplicationOriginalRowRole";

    return roleNames;
}

void ApplicationListModel::sycocaDbChanged()
{
    loadApplications();
}

KService::List ApplicationListModel::queryApplications()
{
    const QStringList blocklist = applicationsBlocklist();
    auto filter = [blocklist](const KService::Ptr &service) -> bool {
        if (service->noDisplay()) {
            return false;
        }
        if (!service->showOnCurrentPlatform()) {
            return false;
        }
        if (isApplicationBlocklisted(service, blocklist)) {
            return false;
        }
        if (service->property<bool>("Terminal")) {
            return false;
        }
        if (!service->isApplication()) {
            return false;
        }

        return true;
    };

    return KApplicationTrader::query(filter);
}

void ApplicationListModel::loadApplications()
{
    qDebug() << "Reloading app list...";

    // This function supports dynamic insertions and deletions to the existing
    // list depending on what is given from queryApplications().

    QMap<QString, int> storageIdMap; // <storageId, index>
    for (int i = 0; i < m_applicationList.size(); ++i) {
        const auto &data = m_applicationList[i];
        storageIdMap.insert(data.storageId, i);
    }

    const KService::List currentApps = queryApplications();
    QList<KService::Ptr> toInsert;

    for (const KService::Ptr &service : currentApps) {
        auto it = storageIdMap.find(service->storageId());
        if (it != storageIdMap.end()) {
            // Service already in m_applicationList
            storageIdMap.erase(it);
        } else {
            // Service needs to be inserted into m_applicationList
            toInsert.append(std::move(service));
        }
    }

    QList<int> toRemove;
    for (int index : storageIdMap.values()) {
        toRemove.append(index);
    }

    std::sort(toRemove.begin(), toRemove.end());

    // Remove indices first, from end to start to avoid indices changing
    for (int i = toRemove.size() - 1; i >= 0; --i) {
        int ind = toRemove[i];

        QString storageId = m_applicationList[ind].storageId;

        beginRemoveRows({}, ind, ind);
        m_applicationList.removeAt(ind);
        endRemoveRows();

        Q_EMIT applicationRemoved(storageId);
    }

    // Append new elements
    for (const KService::Ptr &service : toInsert) {
        ApplicationData data;
        data.name = service->name();
        data.comment = service->comment();
        data.icon = service->icon();
        data.categories = service->categories();
        data.storageId = service->storageId();
        data.entryPath = service->exec();
        data.desktopPath = service->entryPath();
        data.startupNotify = service->property<bool>("StartupNotify");

        beginInsertRows({}, m_applicationList.size(), m_applicationList.size());
        m_applicationList.append(data);
        endInsertRows();
    }
}

QVariant ApplicationListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return QVariant();
    }

    switch (role) {
    case Qt::DisplayRole:
    case ApplicationNameRole:
        return m_applicationList.at(index.row()).name;
    case ApplicationCommentRole:
        return m_applicationList.at(index.row()).comment;
    case ApplicationIconRole:
        return m_applicationList.at(index.row()).icon;
    case ApplicationCategoriesRole:
        return m_applicationList.at(index.row()).categories;
    case ApplicationStorageIdRole:
        return m_applicationList.at(index.row()).storageId;
    case ApplicationEntryPathRole:
        return m_applicationList.at(index.row()).entryPath;
    case ApplicationDesktopRole:
        return m_applicationList.at(index.row()).desktopPath;
    case ApplicationStartupNotifyRole:
        return m_applicationList.at(index.row()).startupNotify;
    case ApplicationOriginalRowRole:
        return index.row();

    default:
        return QVariant();
    }
}

Qt::ItemFlags ApplicationListModel::flags(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }
    return Qt::ItemIsDragEnabled | QAbstractItemModel::flags(index);
}

int ApplicationListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }

    return m_applicationList.count();
}

ApplicationListSearchModel::ApplicationListSearchModel(QObject *parent, ApplicationListModel *model)
    : QSortFilterProxyModel(parent)
    , m_tasksModel(new TaskManager::TasksModel(this))
{
    // Match individual windows rather than group parents, which can't be activated
    m_tasksModel->setGroupMode(TaskManager::TasksModel::GroupDisabled);

    setSourceModel(model);

    setFilterRole(ApplicationListModel::ApplicationNameRole);
    setFilterCaseSensitivity(Qt::CaseInsensitive);

    setSortRole(ApplicationListModel::ApplicationNameRole);
    setSortCaseSensitivity(Qt::CaseInsensitive);
    setSortLocaleAware(true);

    sort(0, Qt::AscendingOrder);
}

QVariantMap ApplicationListSearchModel::itemMap(int row)
{
    QVariantMap map;
    QModelIndex idx = index(row, 0);
    map[QStringLiteral("name")] = data(idx, ApplicationListModel::ApplicationNameRole);
    map[QStringLiteral("comment")] = data(idx, ApplicationListModel::ApplicationCommentRole);
    map[QStringLiteral("icon")] = data(idx, ApplicationListModel::ApplicationIconRole);
    map[QStringLiteral("categories")] = data(idx, ApplicationListModel::ApplicationCategoriesRole);
    map[QStringLiteral("storageId")] = data(idx, ApplicationListModel::ApplicationStorageIdRole);
    map[QStringLiteral("entryPath")] = data(idx, ApplicationListModel::ApplicationEntryPathRole);
    map[QStringLiteral("desktopPath")] = data(idx, ApplicationListModel::ApplicationDesktopRole);
    map[QStringLiteral("startupNotify")] = data(idx, ApplicationListModel::ApplicationStartupNotifyRole);

    return map;
}

void ApplicationListSearchModel::runApplication(const QString &storageId)
{
    if (storageId.isEmpty()) {
        return;
    }

    KService::Ptr service = KService::serviceByStorageId(storageId);
    if (!service) {
        return;
    }

    KIO::ApplicationLauncherJob *job = new KIO::ApplicationLauncherJob(service);
    job->setUiDelegate(new KNotificationJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled));
    job->start();

    KActivities::ResourceInstance::notifyAccessed(QUrl(QStringLiteral("applications:") + service->storageId()), QStringLiteral("org.kde.plasma.kicker"));
}

bool ApplicationListSearchModel::isApplicationBlocklisted(const QString &storageId) const
{
    if (storageId.isEmpty()) {
        return false;
    }

    return ::isApplicationBlocklisted(KService::serviceByStorageId(storageId), applicationsBlocklist());
}

bool ApplicationListSearchModel::isApplicationRunning(const QString &storageId) const
{
    if (storageId.isEmpty()) {
        return false;
    }

    const QString appIdWithoutDesktopSuffix = storageId.endsWith(QLatin1String(".desktop")) ? storageId.chopped(8) : storageId;

    for (int i = 0; i < m_tasksModel->rowCount(); ++i) {
        const QModelIndex idx = m_tasksModel->index(i, 0);
        const QString appId = m_tasksModel->data(idx, TaskManager::AbstractTasksModel::AppId).toString();
        if (appId == storageId || appId == appIdWithoutDesktopSuffix) {
            return true;
        }
    }
    return false;
}

void ApplicationListSearchModel::maximizeApplication(const QString &storageId)
{
    if (storageId.isEmpty()) {
        return;
    }

    const QString appIdWithoutDesktopSuffix = storageId.endsWith(QLatin1String(".desktop")) ? storageId.chopped(8) : storageId;

    // If the app has several windows, bring up the most recently used one
    QModelIndex target;
    QDateTime targetLastActivated;
    for (int i = 0; i < m_tasksModel->rowCount(); ++i) {
        const QModelIndex idx = m_tasksModel->index(i, 0);
        const QString appId = m_tasksModel->data(idx, TaskManager::AbstractTasksModel::AppId).toString();
        if (appId != storageId && appId != appIdWithoutDesktopSuffix) {
            continue;
        }
        const QDateTime lastActivated = m_tasksModel->data(idx, TaskManager::AbstractTasksModel::LastActivated).toDateTime();
        if (!target.isValid() || lastActivated > targetLastActivated) {
            target = idx;
            targetLastActivated = lastActivated;
        }
    }

    if (!target.isValid()) {
        return;
    }

    m_tasksModel->requestActivate(target);
    if (!m_tasksModel->data(target, TaskManager::AbstractTasksModel::IsMaximized).toBool()) {
        m_tasksModel->requestToggleMaximized(target);
    }
}

QVariantMap ApplicationListSearchModel::itemMapForStorageId(const QString &storageId)
{
    for (int row = 0; row < rowCount(); ++row) {
        if (data(index(row, 0), ApplicationListModel::ApplicationStorageIdRole).toString() == storageId) {
            return itemMap(row);
        }
    }
    return {};
}

void ApplicationListSearchModel::setApplicationBlocklisted(const QString &storageId, bool blocklisted)
{
    KService::Ptr service = KService::serviceByStorageId(storageId);
    if (!service) {
        return;
    }

    QStringList blocklist = applicationsBlocklist();
    const QString name = service->desktopEntryName();
    if (blocklisted == blocklist.contains(name)) {
        return;
    }

    if (blocklisted) {
        blocklist.append(name);
    } else {
        blocklist.removeAll(name);
    }

    auto cfg = KSharedConfig::openConfig(QStringLiteral("applications-blocklistrc"));
    KConfigGroup group(cfg, QStringLiteral("Applications"));
    group.writeEntry("blocklist", blocklist);
    cfg->sync();

    if (auto model = qobject_cast<ApplicationListModel *>(sourceModel())) {
        model->loadApplications();
    }
    Q_EMIT blocklistChanged();
}

QVariantList ApplicationListSearchModel::blocklistedApplications() const
{
    QVariantList list;
    const QStringList blocklist = applicationsBlocklist();
    for (const QString &name : blocklist) {
        const KService::Ptr service = KService::serviceByDesktopName(name);
        if (!service || service->noDisplay()) {
            continue;
        }
        QVariantMap map;
        map[QStringLiteral("storageId")] = service->storageId();
        map[QStringLiteral("name")] = service->name();
        map[QStringLiteral("icon")] = service->icon();
        list.append(map);
    }
    return list;
}
