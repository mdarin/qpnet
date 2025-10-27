#include "simulationwidget.h"
#include <QLabel>
#include <QToolButton>
#include <QSpinBox>
#include <QHBoxLayout>
#include <QVBoxLayout>

SimulationWidget::SimulationWidget(QWidget * parent) : QWidget(parent)
{
	ui.setupUi(this);

	connect(ui.bRunFast, SIGNAL(clicked()), SIGNAL(fastSimStart()));
	connect(ui.bRunSlow, SIGNAL(clicked()), SIGNAL(slowSimStart()));
	connect(ui.bStep, SIGNAL(clicked()), SIGNAL(step()));
	connect(ui.bStop, SIGNAL(clicked()), SIGNAL(stopSim()));
	connect(ui.bReset, SIGNAL(clicked()), SIGNAL(reset()));
	connect(this, SIGNAL(fastSimStart()), SLOT(netRunning()));
	connect(this, SIGNAL(slowSimStart()), SLOT(netRunning()));
	connect(this, SIGNAL(stopSim()), SLOT(netStoped()));
	connect(ui.sbSpeed, SIGNAL(valueChanged(int)), SIGNAL(simSpeedChanged(int)));
	netStoped();
}
void SimulationWidget::updateSPMS(qreal value)
{
	ui.spmsLabel->setText(tr("Simulation speed: %1 steps/ms").arg(value));
}
void SimulationWidget::netRunning()
{
	ui.bRunFast->setEnabled(false);
	ui.bRunSlow->setEnabled(false);
	ui.bStep->setEnabled(false);
	ui.bStop->setEnabled(true);
	ui.bReset->setEnabled(false);
}
void SimulationWidget::netStoped()
{
	ui.bRunFast->setEnabled(true);
	ui.bRunSlow->setEnabled(true);
	ui.bStep->setEnabled(true);
	ui.bStop->setEnabled(false);
	ui.bReset->setEnabled(true);
}

void SimulationWidget::changeEvent(QEvent *e)
{
	if(e->type() == QEvent::LanguageChange) ui.retranslateUi(this);
	else QWidget::changeEvent(e);
}
