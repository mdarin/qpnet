#include "AbstractDiscreteStatisticsModel.h"

AbstractDiscreteStatisticsModel::AbstractDiscreteStatisticsModel(QObject *parent)
: QAbstractTableModel(parent), m_steps(0)
{
	m_autoUpdateTimer.setInterval(500);
	connect(&m_autoUpdateTimer, SIGNAL(timeout()), this, SLOT(updateViews()));
}

AbstractDiscreteStatisticsModel::~AbstractDiscreteStatisticsModel()
{

}

void AbstractDiscreteStatisticsModel::reset()
{
	beginResetModel();
	m_steps = 0;
	doReset();
	endResetModel();
}

void AbstractDiscreteStatisticsModel::passSteps(int steps)
{
	m_steps += steps;
}

void AbstractDiscreteStatisticsModel::endStep()
{
	passSteps(1);
}

qint64 AbstractDiscreteStatisticsModel::stepsTotal() const
{
	return m_steps;
}

void AbstractDiscreteStatisticsModel::updateViews()
{
	commitStatistics();
	emit layoutChanged();
}

void AbstractDiscreteStatisticsModel::enableAutoUpdate(bool enable)
{
	if(enable)	m_autoUpdateTimer.start();
	else		m_autoUpdateTimer.stop();
}

void AbstractDiscreteStatisticsModel::setAutoUpdateInterval_ms(int interval_ms)
{
	m_autoUpdateTimer.setInterval(interval_ms);
}
