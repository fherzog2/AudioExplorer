// SPDX-License-Identifier: GPL-2.0-only
#include "ChooseEnabledDirectoriesDialog.h"

#include <ranges>
#include <QBoxLayout>
#include <QDirListing>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QPushButton>

static constexpr int PATH_ROLE = Qt::UserRole + 1;

void forEachModelIndexChild(QAbstractItemModel* model, const QModelIndex& index, std::function<void(const QModelIndex& index)> func)
{
    for (const auto row : std::views::iota(0, model->rowCount(index)))
    {
        const QModelIndex child = model->index(row, 0, index);
        func(child);
    }
}

enum class RecursionControl
{
    CONTINUE,
    SKIP_CHILDREN
};

void forEachModelIndexChildRecursive(QAbstractItemModel* model, const QModelIndex& index, std::function<RecursionControl(const QModelIndex& index)> func)
{
    forEachModelIndexChild(model, index, [model, func](const QModelIndex& child){
        const auto recursion_control = func(child);
        if (recursion_control == RecursionControl::SKIP_CHILDREN)
            return;

        forEachModelIndexChildRecursive(model, child, func);
    });
}

//=============================================================================

ChooseEnabledDirectoriesItemDelegate::ChooseEnabledDirectoriesItemDelegate(QObject* parent)
: QStyledItemDelegate(parent)
{
}

bool ChooseEnabledDirectoriesItemDelegate::editorEvent(QEvent *event, QAbstractItemModel *model, const QStyleOptionViewItem &option, const QModelIndex &index)
{
    const QVariant old_state = index.data(Qt::CheckStateRole);

    const bool result = QStyledItemDelegate::editorEvent(event, model, option, index);

    if (result && old_state.isValid() && old_state != index.data(Qt::CheckStateRole))
    {
        Q_EMIT checkStateChangedByUser(index);
    }

    return result;
}

//=============================================================================

ChooseEnabledDirectoriesDialog::ChooseEnabledDirectoriesDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Choose enabled folders"));

    _model = new QStandardItemModel(this);

    auto item_delegate = new ChooseEnabledDirectoriesItemDelegate(this);

    _tree_view = new QTreeView(this);
    _tree_view->setModel(_model);
    _tree_view->setItemDelegate(item_delegate);
    _tree_view->setHeaderHidden(true);

    _warning_label = new QLabel(this);
    _warning_label->hide();

    auto button_box = new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel|QDialogButtonBox::Reset, this);

    auto layout = new QVBoxLayout(this);
    layout->addWidget(_tree_view);
    layout->addWidget(_warning_label);
    layout->addWidget(button_box);

    connect(button_box, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(button_box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(button_box->button(QDialogButtonBox::Reset), &QPushButton::clicked,
            this, &ChooseEnabledDirectoriesDialog::reset);
    connect(item_delegate, &ChooseEnabledDirectoriesItemDelegate::checkStateChangedByUser,
            this, &ChooseEnabledDirectoriesDialog::adaptCheckStateForParentsAndChildren);

    resize(800, 600);
}

void ChooseEnabledDirectoriesDialog::addRoot(const QString& root_dir)
{
    {
        auto absolute_root_dir = QFileInfo(root_dir).absoluteFilePath();
        auto root_item = new QStandardItem(absolute_root_dir);
        root_item->setCheckable(true);
        root_item->setCheckState(Qt::Checked);
        root_item->setData(absolute_root_dir, PATH_ROLE);
        root_item->setFlags(root_item->flags() & ~Qt::ItemIsEditable);
        _model->appendRow(root_item);

        _absolute_path_to_item_map[absolute_root_dir] = root_item;
    }

    for (const auto& entry : QDirListing(root_dir, QDirListing::IteratorFlag::DirsOnly|QDirListing::IteratorFlag::IncludeHidden|QDirListing::IteratorFlag::Recursive))
    {
        auto item = new QStandardItem(entry.fileName());
        item->setCheckable(true);
        item->setCheckState(Qt::Checked);
        item->setData(entry.absoluteFilePath(), PATH_ROLE);
        item->setFlags(item->flags() & ~Qt::ItemIsEditable);
        _absolute_path_to_item_map[entry.absoluteFilePath()] = item;

        // find parent and append new child

        _absolute_path_to_item_map.find(entry.absolutePath())->second->appendRow(item);
    }
}

void ChooseEnabledDirectoriesDialog::setEnabledDirs(const QStringList& enabled_dirs)
{
    // clear previous check state

    forEachModelIndexChildRecursive(_model, QModelIndex(), [this](const QModelIndex& child){
        setCheckState(child, Qt::Unchecked);

        return RecursionControl::CONTINUE;
    });

    // check the enabled dirs

    QStringList non_existant_dirs;

    for (const auto& enabled_dir : enabled_dirs)
    {
        const QFileInfo enabled_dir_info(enabled_dir);
        const auto item_it = _absolute_path_to_item_map.find(enabled_dir_info.absoluteFilePath());
        if (item_it != _absolute_path_to_item_map.end())
        {
            const QModelIndex enabled_index = item_it->second->index();
            setCheckState(enabled_index, Qt::Checked);
            adaptCheckStateForParentsAndChildren(enabled_index);

            for (auto parent_index = enabled_index.parent(); parent_index.isValid(); parent_index = parent_index.parent())
            {
                _tree_view->expand(parent_index);
            }
        }
        else
        {
            non_existant_dirs << enabled_dir_info.absoluteFilePath();
        }
    }

    _warning_label->setVisible(!non_existant_dirs.empty());
    _warning_label->setText(tr("⚠️ Some previously enabled folders cannot be found anymore!"));
    QString hint = tr("Pressing OK will drop previous invalid folder references.");
    _warning_label->setToolTip(hint + "\n\n" + non_existant_dirs.join("\n"));
}

QStringList ChooseEnabledDirectoriesDialog::getEnabledDirs() const
{
    QStringList enabled;

    forEachModelIndexChildRecursive(_model, QModelIndex(), [&enabled](const QModelIndex& child){
        if (getCheckState(child) == Qt::Checked)
        {
            enabled.push_back(child.data(PATH_ROLE).toString());

            // no need to iterate the children of a enabled dir, they are implicitly enabled as well
            return RecursionControl::SKIP_CHILDREN;
        }

        return RecursionControl::CONTINUE;
    });

    return enabled;
}

/**
 * @brief Prints the tree content into a string.
 */
QString ChooseEnabledDirectoriesDialog::formatAsString() const
{
    QString result;
    QDebug stream(&result);
    stream.noquote();

    auto count_parents = [](const QModelIndex& index){
        int count = 0;
        auto parent = index.parent();

        while(parent.isValid())
        {
            parent = parent.parent();
            ++count;
        }

        return count;
    };

    stream << "Tree:\n";

    forEachModelIndexChildRecursive(_model, QModelIndex(), [&stream, count_parents](const QModelIndex& child){
        stream << QString("  ").repeated(count_parents(child)) << child.data().toString() << getCheckState(child) << "\n";

        return RecursionControl::CONTINUE;
    });

    return result;
}

QString ChooseEnabledDirectoriesDialog::getShortDisplayTextForEnabledDirs(const QStringList& all_dirs, const QStringList& enabled_dirs)
{
    if (all_dirs == enabled_dirs)
        return tr("📁 All");

    if (enabled_dirs.empty())
        return QString();

    if (enabled_dirs.size() == 1)
        return tr("📁 %1").arg(QFileInfo(enabled_dirs.front()).fileName());

    // select the directory with the most children

    std::map<size_t, std::vector<QString>> enable_dirs_sorted_by_number_of_children;
    for (const auto& dir : enabled_dirs)
    {
        size_t count = 0;
        for([[maybe_unused]] const auto& child : QDirListing(dir, QDirListing::IteratorFlag::DirsOnly|QDirListing::IteratorFlag::IncludeHidden|QDirListing::IteratorFlag::Recursive))
        {
            ++count;
        }

        enable_dirs_sorted_by_number_of_children[count].push_back(dir);
    }

    const auto last = enable_dirs_sorted_by_number_of_children.rbegin();
    return tr("📁 %1, ...").arg(QFileInfo(last->second.front()).fileName());
}

/**
 * @brief Should be called after the check state of index has been actively changed, for example because the user clicked on the check box.
 */
void ChooseEnabledDirectoriesDialog::adaptCheckStateForParentsAndChildren(const QModelIndex& index) const
{
    // set parent check state based on their children

    for(auto parent = index.parent(); parent.isValid(); parent = parent.parent())
    {
        int partially_checked_count = 0;
        int checked_count = 0;
        forEachModelIndexChild(_model, parent, [&checked_count, &partially_checked_count](const QModelIndex& child){
            const auto check_state = getCheckState(child);
            if (check_state == Qt::Checked)
            {
                ++checked_count;
            }
            else if (check_state == Qt::PartiallyChecked)
            {
                ++partially_checked_count;
            }
        });

        if (checked_count == _model->rowCount(parent))
            setCheckState(parent, Qt::Checked);
        else if (checked_count + partially_checked_count > 0)
            setCheckState(parent, Qt::PartiallyChecked);
        else
            setCheckState(parent, Qt::Unchecked);
    }

    // children inherit the check state from the item, either checked or unchecked

    forEachModelIndexChildRecursive(_model, index, [this, index](const QModelIndex& child){
        setCheckState(child, getCheckState(index));

        return RecursionControl::CONTINUE;
    });
}

void ChooseEnabledDirectoriesDialog::setCheckState(const QModelIndex& index, Qt::CheckState check_state) const
{
    if (auto item = _model->itemFromIndex(index))
        item->setCheckState(check_state);
}

Qt::CheckState ChooseEnabledDirectoriesDialog::getCheckState(const QModelIndex& index)
{
    return index.data(Qt::CheckStateRole).value<Qt::CheckState>();
}

void ChooseEnabledDirectoriesDialog::reset() const
{
    // check all items

    forEachModelIndexChildRecursive(_model, QModelIndex(), [this](const QModelIndex& child){
        setCheckState(child, Qt::Checked);

        return RecursionControl::CONTINUE;
    });
}