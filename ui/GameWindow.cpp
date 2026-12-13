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
#include "core/GameManager.h"
#include <QLocale>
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
    // Remove the previous shortcut if one exists
    delete houseAdvantageShortcut;

    houseAdvantageShortcut = new QShortcut(
        QKeySequence(Qt::Key_X),
        this
        );

    houseAdvantageShortcut->setContext(
        Qt::WidgetWithChildrenShortcut
        );

    houseAdvantageShortcut->setAutoRepeat(false);

    connect(
        houseAdvantageShortcut,
        &QShortcut::activated,
        this,
        [this, provider = std::move(explanationProvider)]() {

            QString explanation =
                QString::fromStdString(provider());

            QMessageBox messageBox(this);

            messageBox.setWindowTitle(
                "Understanding the House Advantage"
                );

            messageBox.setIcon(QMessageBox::Information);

            messageBox.setTextFormat(Qt::PlainText);

            messageBox.setText(explanation);

            messageBox.setStandardButtons(QMessageBox::Ok);

            messageBox.setStyleSheet(
                "QMessageBox {"
                "    background-color: #ffffff;"
                "}"
                "QLabel {"
                "    color: #222222;"
                "    background-color: transparent;"
                "    font-size: 14px;"
                "}"
                "QPushButton {"
                "    background-color: #2e8b57;"
                "    color: white;"
                "    border-radius: 6px;"
                "    padding: 10px 20px;"
                "}"
                );

            messageBox.exec();
        }
        );

    connect(
        houseAdvantageShortcut,
        &QShortcut::activatedAmbiguously,
        this,
        []() {
            qWarning() << "Ambiguous X shortcut detected";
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

void GameWindow::setupBankBalance(
    QLabel* label,
    GameManager& manager)
{
    bankBalanceLabel = label;

    balanceManager = &manager;

    updateBankBalance();
}

void GameWindow::updateBankBalance()
{
    if (!bankBalanceLabel || !balanceManager) {
        return;
    }

    Money balance = balanceManager->getBalance();

    QLocale locale(
        QLocale::English,
        QLocale::Canada
        );

    QString formattedBalance =
        locale.toCurrencyString(balance / 100.0);

    bankBalanceLabel->setText(
        "Bank Balance: " + formattedBalance
        );
}
void GameWindow::showResultMessage(const QString& message)
{
    showActionMessage(message);
}

void GameWindow::setupHouseAdvantage(
    QLabel* label,
    GameManager& manager)
{
    if (label) {

        label->setText(
            "Press X to see the house advantage"
            );

        label->setAlignment(Qt::AlignCenter);
    }

    setupHouseAdvantageShortcut(
        [&manager]() {

            return manager
                .getHouseAdvantageExplanation();
        }
        );
}

void GameWindow::setupCommonUI(
    GameManager& manager,
    QLabel* balanceLabel,
    QLabel* advantageLabel)
{
    setupBankBalance(
        balanceLabel,
        manager
        );

    setupHouseAdvantage(
        advantageLabel,
        manager
        );
    if (observedManager) {
        observedManager->removeBankObserver(this);
    }

    observedManager = &manager;

    observedBankLabel = bankBalanceLabel;

    observedManager->addBankObserver(this);

    onBalanceChanged(observedManager->getBalance());
}

#include <QLocale>

void GameWindow::onBalanceChanged(Money newBalance)
{
    if (!observedBankLabel) {
        return;
    }

    QLocale locale(
        QLocale::English,
        QLocale::Canada
        );

    observedBankLabel->setText(
        "Bank Balance: " +
        locale.toCurrencyString(newBalance / 100.0)
        );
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

GameWindow::~GameWindow()
{
    if (observedManager != nullptr) {
        observedManager->removeBankObserver(this);
        observedManager = nullptr;
        qDebug() << "GameWindow observer removed";
    }

    observedBankLabel = nullptr;
    bankBalanceLabel = nullptr;
    balanceManager = nullptr;
    actionLabel = nullptr;
}