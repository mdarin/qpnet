#ifndef StatisticsCommon_h__
#define StatisticsCommon_h__

#include <QMetaType>

class StatisticsSettings
{
public:
	static StatisticsSettings Invalid();
	static StatisticsSettings quickPlaceSettings();
	static StatisticsSettings quickTransitionSettings();
	static void saveQuickPlaceSettings(const StatisticsSettings& settings);
	static void saveQuickTransitionSettings(const StatisticsSettings& settings);

	bool operator==(const StatisticsSettings& s) const;
	bool operator!=(const StatisticsSettings& s) const {return !operator==(s);}

	StatisticsSettings();
	bool isValid() const {return m_isValid;}	///< Являются ли настройки действительными
	//плотность вероятности
	bool collectProbabilityDensity;
	enum DensityMinMaxDetermination {MinMaxAuto, MinMaxManual} densityMinMaxDetermination;
	int densityAutoMinMaxSteps;
	int densityManualMin;
	int densityManualMax;
	int densityBinsCount;
	//распределение вероятности
	bool collectCumulativeDistribution;
	int cumulativeDistributionCellsCount;
	//история изменения значения
	bool collectHistory;
	QString historyFileName;

private:
	bool m_isValid;
};

Q_DECLARE_METATYPE(StatisticsSettings);

#endif // StatisticsCommon_h__
