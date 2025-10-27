#ifndef ValueStatisticsRecord_h__
#define ValueStatisticsRecord_h__

#include "StatisticsRecord.h"

/**	Статистика изменения значения величины. 
  *	Статистика обновляется методом registerValueChange только при изменении
  *	значения (при этом учитываются все такты, на которых значение не изменялось).
  *	Чтобы принудительно обновить статистику, вызывайте registerValueChangeCommit.	*/
class ValueStatisticsRecord : public StatisticsRecord
{
public:
	ValueStatisticsRecord(void);
	~ValueStatisticsRecord(void);

	int value() const;
	/**	Сообщить, что величина имеет значение newValue на такте step.
	  *	Если значение не отличается от предыдущего, статистика не обновится	*/
	void registerValueChange(int newValue, qint64 step);
	/**	Сообщить, что величина имеет значение newValue на такте step и обновить статистику, даже если значение не изменилось. */
	void registerValueChangeCommit(int newValue, qint64 step);

private:
	int m_prevVal;			///< значение величины при прошлой проверке

	void doRegisterValueChange(int newValue, qint64 step, bool commit);
	virtual void doReset();
};

#endif // ValueStatisticsRecord_h__
