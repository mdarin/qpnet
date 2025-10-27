#ifndef IntervalStatisticsRecord_h__
#define IntervalStatisticsRecord_h__

#include "StatisticsRecord.h"

/**	—татистика изменени€ интервала наступлени€ событи€.	*/
class IntervalStatisticsRecord : public StatisticsRecord
{
public:
	IntervalStatisticsRecord(void);
	~IntervalStatisticsRecord(void);

	int value() const;

	/**	—ообщить, что событие произошло на такте step	*/
	void registerEvent(qint64 step);
	virtual void doReset();

private:
	int m_lastInterval;
};

#endif // IntervalStatisticsRecord_h__
