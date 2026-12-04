#include "QtCardAnimation.h"
#include "GameWindow.h"
#include <QDebug>
#include <utility>
#include "core/RulesTutorial.h"
#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QShortcut>
#include <QKeySequence>
#include <QMessageBox>
#include <QString>
#include <utility>

GameWindow::GameWindow(QWidget* parent)
    : QWidget(parent),
    cardAnimation(std::make_unique<QtCardAnimation>())
{
}

void GameWindow::setActionLabel(QLabel* label)
{
    actionLabel = label;
}

void GameWindow::setupHouseAdvantageShortcut(
    std::function<std::string()> explanationProvider)
{
    QShortcut* shortcut = new QShortcut(
        QKeySequence(Qt::Key_X),
        this
        );

    shortcut->setContext(
        Qt::WidgetWithChildrenShortcut
        );

    shortcut->setAutoRepeat(false);

    connect(
        shortcut,
        &QShortcut::activated,
        this,
        [this, provider = std::move(explanationProvider)]() {

            QString explanation =
                QString::fromStdString(provider());

            QMessageBox message(this);

            message.setWindowTitle(
                "Understanding the House Advantage"
                );

            message.setIcon(
                QMessageBox::Information
                );

            message.setTextFormat(Qt::PlainText);

            message.setText(explanation);

            message.setStandardButtons(
                QMessageBox::Ok
                );

            message.exec();
        }
        );
}
void GameWindow::showActionMessage(const QString& message)
{
    if (actionLabel) {
        actionLabel->setText(message);
    }

    qDebug() << message;
}

void GameWindow::showResultMessage(const QString& message)
{
    showActionMessage(message);
}

void GameWindow::showRulesTutorial(
    const std::vector<std::string>& rules)
{
    RulesTutorial tutorial("Game Tutorial", rules);
    QDialog dialog(this);
    dialog.setWindowTitle("Game Tutorial");
    dialog.resize(500, 350);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);

    QLabel* progressLabel = new QLabel(&dialog);
    QLabel* rulesLabel = new QLabel(&dialog);

    rulesLabel->setWordWrap(true);

    QPushButton* nextButton =
        new QPushButton("Next", &dialog);

    QPushButton* closeButton =
        new QPushButton("Close", &dialog);

    layout->addWidget(progressLabel);
    layout->addWidget(rulesLabel);
    layout->addStretch();
    layout->addWidget(nextButton);
    layout->addWidget(closeButton);

    auto updateTutorial = [&]() {

        rulesLabel->setText(
            QString::fromStdString(
                tutorial.getCurrentStep()
                )
            );

        progressLabel->setText(
            QString("Step %1 of %2")
                .arg(tutorial.getStepNumber())
                .arg(tutorial.getTotalSteps())
            );

        nextButton->setVisible(
            !tutorial.isFinished()
            );
    };

    connect(
        nextButton,
        &QPushButton::clicked,
        &dialog,
        [&]() {
            tutorial.next();
            updateTutorial();
        }
        );

    connect(
        closeButton,
        &QPushButton::clicked,
        &dialog,
        &QDialog::accept
        );

    updateTutorial();

    dialog.exec();
}

void GameWindow::animateDeal(
    QWidget* card,
    const QPoint& start,
    const QPoint& end,
    std::function<void()> onFinished)
{
    cardAnimation->animateDeal(
        card,
        start,
        end,
        std::move(onFinished)
        );
}
void GameWindow::showRulesTutorial(RulesTutorial tutorial)
{
    QDialog dialog(this);

    dialog.setWindowTitle(
        QString::fromStdString(tutorial.getTitle())
        );

    dialog.resize(500, 350);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);

    QLabel* progressLabel = new QLabel(&dialog);
    QLabel* rulesLabel = new QLabel(&dialog);

    rulesLabel->setWordWrap(true);
    rulesLabel->setStyleSheet(
        "color: #182235;"
        "font-size: 16px;"
        );

    progressLabel->setStyleSheet(
        "color: #555555;"
        "font-size: 14px;"
        "font-weight: bold;"
        );

    QPushButton* nextButton =
        new QPushButton("Next", &dialog);

    QPushButton* closeButton =
        new QPushButton("Close", &dialog);

    layout->addWidget(progressLabel);
    layout->addWidget(rulesLabel);
    layout->addStretch();
    layout->addWidget(nextButton);
    layout->addWidget(closeButton);

    auto updateTutorial = [&]() {

        rulesLabel->setText(
            QString::fromStdString(
                tutorial.getCurrentStep()
                )
            );

        progressLabel->setText(
            QString("Step %1 of %2")
                .arg(tutorial.getStepNumber())
                .arg(tutorial.getTotalSteps())
            );

        nextButton->setVisible(
            !tutorial.isFinished()
            );
    };

    connect(
        nextButton,
        &QPushButton::clicked,
        &dialog,
        [&]() {
            tutorial.next();
            updateTutorial();
        }
        );

    connect(
        closeButton,
        &QPushButton::clicked,
        &dialog,
        &QDialog::accept
        );

    updateTutorial();

    dialog.exec();
}

void GameWindow::animateFlip(
    QWidget* card,
    std::function<void()> onFinished)
{
    cardAnimation->animateFlip(
        card,
        std::move(onFinished)
        );
}