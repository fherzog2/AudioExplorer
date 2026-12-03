// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QDialog>
#include <QLabel>
#include <QStandardItemModel>
#include <QStyledItemDelegate>
#include <QTreeView>

class ChooseEnabledDirectoriesItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    ChooseEnabledDirectoriesItemDelegate(QObject* parent);

    bool editorEvent(QEvent *event, QAbstractItemModel *model, const QStyleOptionViewItem &option, const QModelIndex &index) override;

Q_SIGNALS:
    void checkStateChangedByUser(const QModelIndex& index);
};

class ChooseEnabledDirectoriesDialog : public QDialog
{
    Q_OBJECT

public:
    ChooseEnabledDirectoriesDialog(QWidget* parent);

    void addRoot(const QString& root_dir);

    void setEnabledDirs(const QStringList& enabled_dirs);
    QStringList getEnabledDirs() const;

    QString formatAsString() const;

    static QString getShortDisplayTextForEnabledDirs(const QStringList& all_dirs, const QStringList& enabled_dirs);

private:
    void adaptCheckStateForParentsAndChildren(const QModelIndex& index) const;
    void setCheckState(const QModelIndex& index, Qt::CheckState check_state) const;
    static Qt::CheckState getCheckState(const QModelIndex& index);
    void reset() const;

    QTreeView* _tree_view = nullptr;
    QLabel* _warning_label = nullptr;
    QStandardItemModel* _model;
    std::unordered_map<QString, QStandardItem*> _absolute_path_to_item_map;
};