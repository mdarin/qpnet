#include "IntervalStatisticsRecord.h"
#include <QReadWriteLock>

IntervalStatisticsRecord::IntervalStatisticsRecord(void)
: m_lastInterval(0)
{
}

IntervalStatisticsRecord::~IntervalStatisticsRecord(void)
{
}

int IntervalStatisticsRecord::value() const
{
	return m_lastInterval;
}

void IntervalStatisticsRecord::doReset()
{
	m_lastInterval = 0;
}

void IntervalStatisticsRecord::registerEvent(qint64 step)
{
	if(m_stepUpdated == -1)
	{
		//первое значение после сброса/создани€. Ќе регистрируем интервал
		m_stepUpdated = step;
		return;
	}
	m_lastInterval = step - m_stepUpdated;

	m_lock.lockForWrite();
	m_genAcc(m_lastInterval, weight = 1);
	if(m_settings.collectProbabilityDensity) m_densAcc(m_lastInterval, weight = 1);

	//запишем историю
	if(m_settings.collectHistory)
	{
		appendHistoryRecord(QString::number(step) + "; " + QString::number(m_lastInterval) + '\n');
	}
	m_lock.unlock();
	m_stepUpdated = step;
}
