#ifndef SIMULATIONWIDGET_H_
#define SIMULATIONWIDGET_H_

#include <QWidget>
#include "ui_simulationwidget.h"

class SimulationWidget : public QWidget 
{
	Q_OBJECT
public:
	SimulationWidget(QWidget * parent = 0);
public slots:
	void updateSPMS(qreal);
	void netRunning();
	void netStoped();
signals:
	void simSpeedChanged(int speed);
	void fastSimStart();
	void slowSimStart();
	void step();
	void stopSim();
	void reset();

private:
	Ui::SimulationWidget ui;
	virtual void changeEvent(QEvent *);
};
#endif /*SIMULATIONDOCK_H_*/
