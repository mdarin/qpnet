#ifndef IStatisticsProvider_h__
#define IStatisticsProvider_h__

#include "StatisticsTypes.h"

class IStatisticsProvider
{
public:
	virtual int value() const = 0;		///< Последнее значение изменяемой величины
	virtual int min() const = 0;
	virtual int max() const = 0;
	virtual double mean() const = 0;			///< Среднее значение - математическое ожидание.
	virtual double stdDeviation() const = 0;	///< Средневквадратическое отклонение. 
	virtual THistogram probDensity() const = 0;	///< Гисторгамма плотности вероятности.
	virtual THistogram cumulativeDistribution() const = 0;///< Функция распределения.

	virtual void setSettings(const StatisticsSettings& settings) = 0;///< Задать настройки сбора статистики.
	virtual const StatisticsSettings& settings() const = 0;

	virtual void reset() = 0;
};

#endif // IStatisticsProvider_h__
