#include "ValueStatisticsRecord.h"
#include <QReadWriteLock>

ValueStatisticsRecord::ValueStatisticsRecord(void)
: m_prevVal(0)
{
}

ValueStatisticsRecord::~ValueStatisticsRecord(void)
{
}

int ValueStatisticsRecord::value() const
{
	return m_prevVal;
}

void ValueStatisticsRecord::registerValueChange(int newValue, qint64 step)
{
	doRegisterValueChange(newValue, step, false);
}

void ValueStatisticsRecord::registerValueChangeCommit(int newValue, qint64 step)
{
	doRegisterValueChange(newValue, step, true);
}

void ValueStatisticsRecord::doRegisterValueChange(int newValue, qint64 step,  bool commit)
{
	if(m_stepUpdated == -1)
	{//первое значение после сброса/создания
		m_prevVal = -1;
		m_stepUpdated = step-1;
	}
	//в случае, если значение не поменялось с прошлой проверки, обновляем аккумулятор только при флаге commit
	if(!commit && m_prevVal == newValue) return;
	int stepsPassed = step - m_stepUpdated;
	if(stepsPassed)
	{
		m_lock.lockForWrite();
		//если прошло больше одного такта, добавим значение с большим весом, которое продержалось все эти такты
		if(stepsPassed > 1)
		{
			m_genAcc(m_prevVal, weight = stepsPassed-1);
			if(m_settings.collectProbabilityDensity) m_densAcc(m_prevVal, weight = stepsPassed-1);
		}
		//добавим новое значение
		m_genAcc(newValue, weight = 1);
		if(m_settings.collectProbabilityDensity) m_densAcc(newValue, weight = 1);

		//запишем историю
		if(m_settings.collectHistory)
		{
			appendHistoryRecord(QString::number(step) + "; " + QString::number(newValue) + '\n');
		}
		m_lock.unlock();

		m_prevVal = newValue;
		m_stepUpdated = step;
	}
}

void ValueStatisticsRecord::doReset()
{
	m_prevVal = 0;
}

