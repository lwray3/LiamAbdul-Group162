#ifndef STATISTICSWINDOW_H
#define STATISTICSWINDOW_H

#include <QWidget>
#include "core/IDataStorage.h"

namespace Ui {
class StatisticsWindow;
}

class StatisticsWindow : public QWidget
{
    Q_OBJECT

private:
    Ui::StatisticsWindow* ui;
    IDataStorage& storage;

    int playerId = 1;

public:
    explicit StatisticsWindow(
        IDataStorage& storage,
        QWidget* parent = nullptr
        );

    ~StatisticsWindow();

private slots:
    void updateStatistics();
    void onMainMenu();
signals:
    void backRequested();
};

#endif