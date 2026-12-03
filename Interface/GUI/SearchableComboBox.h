#ifndef SEARCHABLE_COMBO_BOX_H
#define SEARCHABLE_COMBO_BOX_H

#include <QAbstractItemView>
#include <QComboBox>
#include <QCompleter>
#include <QLineEdit>
#include <QString>

// Configures a QComboBox to keep its dropdown while allowing case-insensitive substring search.
inline void makeSearchableComboBox(QComboBox* combo, const QString& placeholder = QStringLiteral("Type to search..."))
{
    if (!combo)
    {
        return;
    }

    combo->setEditable(true);
    combo->setInsertPolicy(QComboBox::NoInsert);

    if (QLineEdit* edit = combo->lineEdit())
    {
        edit->setPlaceholderText(placeholder);
    }

    QCompleter* completer = new QCompleter(combo->model(), combo);
    completer->setCompletionMode(QCompleter::PopupCompletion);
    completer->setFilterMode(Qt::MatchContains);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setMaxVisibleItems(10);

    if (QAbstractItemView* popup = completer->popup())
    {
        popup->setObjectName(QStringLiteral("searchableComboPopup"));
    }

    QObject::connect(completer, QOverload<const QString&>::of(&QCompleter::activated), combo,
        [combo](const QString& text) {
            const int idx = combo->findText(text, Qt::MatchExactly);
            if (idx >= 0)
            {
                combo->setCurrentIndex(idx);
            }
        });

    combo->setCompleter(completer);
    combo->setCurrentIndex(-1);
    combo->clearEditText();
}

// Resolves the combo's current text to a valid item index, or returns -1 if no item matches.
inline int resolveSearchableComboIndex(QComboBox* combo)
{
    if (!combo || combo->count() == 0)
    {
        return -1;
    }

    const QString text = combo->currentText().trimmed();
    if (text.isEmpty())
    {
        return -1;
    }

    const int currentIdx = combo->currentIndex();
    if (currentIdx >= 0 && combo->itemText(currentIdx).compare(text, Qt::CaseInsensitive) == 0)
    {
        return currentIdx;
    }

    const int exactIdx = combo->findText(text, Qt::MatchFixedString);
    if (exactIdx >= 0)
    {
        combo->setCurrentIndex(exactIdx);
        return exactIdx;
    }

    return -1;
}

#endif // SEARCHABLE_COMBO_BOX_H

